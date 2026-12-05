// MODULE: render/software_retro_effect
// RESPONSIBILITY: Implementation of apply_retro_effect.
// DEPENDS ON: render/software_retro_effect.h, render/retro_motion.h, render/color_resolver.h
// EXPOSES: see software_retro_effect.h
#include "render/software_retro_effect.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "render/color_resolver.h"
#include "render/retro_motion.h"

namespace witty {

namespace {

constexpr int kGlowRadius = 2;  // pixels; two box passes of this radius look like a soft blur
constexpr float kGlowGain = 0.6f;
constexpr int kScanlineSpacing = 3;
constexpr float kScanlineAlpha = 0.2f;
constexpr float kCrtScanlineAlpha = 0.14f;
constexpr float kVignetteStart = 0.55f;  // share of the radius that stays clear
constexpr float kVignetteAlpha = 0.65f;
constexpr float kCrtVignetteAlpha = 0.4f;
constexpr float kBandHeightShare = 0.14f;
constexpr float kBandAlpha = 0.05f;
constexpr float kByteMax = 255.0f;

struct Rgb8 {
    float r;
    float g;
    float b;
};

Rgb8 unpack(std::uint32_t pixel) {
    return {static_cast<float>((pixel >> 16) & 0xFF), static_cast<float>((pixel >> 8) & 0xFF),
            static_cast<float>(pixel & 0xFF)};
}

std::uint32_t pack(const Rgb8& color) {
    auto byte = [](float value) { return static_cast<std::uint32_t>(std::clamp(value, 0.0f, kByteMax) + 0.5f); };  // rounds like lround for 0..255
    return 0xFF000000u | (byte(color.r) << 16) | (byte(color.g) << 8) | byte(color.b);
}

// One box blur pass along the rows (horizontal) or the columns. The window sum moves one step at a time
// (add the entering pixel, subtract the leaving one); the values are whole numbers, so the sums are exact.
void blur_pass(const std::vector<Rgb8>& source, std::vector<Rgb8>& target, int width, int height, bool horizontal) {
    int lines = horizontal ? height : width;
    int length = horizontal ? width : height;
    float count = static_cast<float>(2 * kGlowRadius + 1);
    for (int line = 0; line < lines; ++line) {
        auto index_at = [&](int position) {
            int at = std::clamp(position, 0, length - 1);
            return horizontal ? static_cast<std::size_t>(line * width + at) : static_cast<std::size_t>(at * width + line);
        };
        Rgb8 sum = {0.0f, 0.0f, 0.0f};
        for (int offset = -kGlowRadius; offset <= kGlowRadius; ++offset) {
            const Rgb8& entering = source[index_at(offset)];
            sum = {sum.r + entering.r, sum.g + entering.g, sum.b + entering.b};
        }
        for (int position = 0; position < length; ++position) {
            target[index_at(position)] = {sum.r / count, sum.g / count, sum.b / count};
            const Rgb8& entering = source[index_at(position + kGlowRadius + 1)];
            const Rgb8& leaving = source[index_at(position - kGlowRadius)];
            sum = {sum.r + entering.r - leaving.r, sum.g + entering.g - leaving.g, sum.b + entering.b - leaving.b};
        }
    }
}

std::vector<Rgb8> blurred_copy(const PixelCanvas& canvas) {
    std::size_t count = static_cast<std::size_t>(canvas.width()) * static_cast<std::size_t>(canvas.height());
    std::vector<Rgb8> first(count);
    std::vector<Rgb8> second(count);
    for (std::size_t index = 0; index < count; ++index) {
        first[index] = unpack(canvas.pixels()[index]);
    }
    for (int pass = 0; pass < 2; ++pass) {
        blur_pass(first, second, canvas.width(), canvas.height(), true);
        blur_pass(second, first, canvas.width(), canvas.height(), false);
    }
    return first;
}

// The middle of the picture and the distance from it to a corner, worked out once per frame.
struct VignetteShape {
    float center_x;
    float center_y;
    float radius;
};

VignetteShape vignette_shape(int width, int height) {
    float half_width = static_cast<float>(width) / 2.0f;
    float half_height = static_cast<float>(height) / 2.0f;
    return {half_width, half_height, std::sqrt(half_width * half_width + half_height * half_height)};
}

// How much black lies over the pixel (0..1): vignette and scanlines.
float darkness_at(int x, int y, const VignetteShape& shape, bool calm, float strength) {
    float dx = static_cast<float>(x) + 0.5f - shape.center_x;
    float dy = static_cast<float>(y) + 0.5f - shape.center_y;
    float distance = std::sqrt(dx * dx + dy * dy) / shape.radius;
    float ramp = std::clamp((distance - kVignetteStart) / (1.0f - kVignetteStart), 0.0f, 1.0f);
    float vignette = ramp * std::min(1.0f, (calm ? kCrtVignetteAlpha : kVignetteAlpha) * strength);
    float scanline =
        (y % kScanlineSpacing == 1) ? std::min(1.0f, (calm ? kCrtScanlineAlpha : kScanlineAlpha) * strength) : 0.0f;
    return 1.0f - (1.0f - vignette) * (1.0f - scanline);
}

// White laid over the pixel by the rolling band (0..kBandAlpha), brightest in the middle of the band.
float band_light_at(int y, int height, float position) {
    float band_height = static_cast<float>(height) * kBandHeightShare;
    float top = position * (static_cast<float>(height) + band_height) - band_height;
    float inside = (static_cast<float>(y) + 0.5f - top) / band_height;
    if (inside < 0.0f || inside > 1.0f) {
        return 0.0f;
    }
    return kBandAlpha * (1.0f - std::abs(inside - 0.5f) * 2.0f);
}

// The picture pixel with its glow. Bright text glows; a bright background does not blow out (screen blend).
Rgb8 glowing(const Rgb8& base, const Rgb8& glow) {
    auto screen = [](float under, float over) {
        return kByteMax - (kByteMax - under) * (1.0f - kGlowGain * over / kByteMax);
    };
    return {screen(base.r, glow.r), screen(base.g, glow.g), screen(base.b, glow.b)};
}

}  // namespace

void apply_retro_effect(PixelCanvas& canvas, const SceneView& scene) {
    int width = canvas.width();
    int height = canvas.height();
    bool calm = scene.theme.effect == ScreenEffect::Crt;
    RetroMotion motion = calm ? RetroMotion{} : retro_motion(scene.effect_time_ms);
    float strength = static_cast<float>(scene.theme.effect_strength) / 100.0f;
    VignetteShape shape = vignette_shape(width, height);
    std::vector<Rgb8> glow = blurred_copy(canvas);
    std::vector<std::uint32_t> flat(canvas.pixels(), canvas.pixels() + glow.size());
    int shift_x = static_cast<int>(std::lround(motion.shift_x));
    int shift_y = static_cast<int>(std::lround(motion.shift_y));
    Rgb8 outside = unpack(pack_color(color_from_rgb(outer_color(scene.theme))));
    std::uint32_t* target = canvas.mutable_pixels();
    for (int y = 0; y < height; ++y) {
        float band = calm ? 0.0f : band_light_at(y, height, motion.band_position);
        for (int x = 0; x < width; ++x) {
            int source_x = x - shift_x;
            int source_y = y - shift_y;
            Rgb8 color = outside;
            if (source_x >= 0 && source_y >= 0 && source_x < width && source_y < height) {
                std::size_t index = static_cast<std::size_t>(source_y * width + source_x);
                color = glowing(unpack(flat[index]), glow[index]);
            }
            float keep = (1.0f - darkness_at(x, y, shape, calm, strength)) * (1.0f - motion.flicker_alpha);
            float white = kByteMax * band;
            target[static_cast<std::size_t>(y * width + x)] =
                pack({color.r * keep + white, color.g * keep + white, color.b * keep + white});
        }
    }
}

}  // namespace witty
