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

// What does not move: the glowing picture and how much of it the vignette and scanlines let through. It only has
// to be worked out again when the picture, the size, the look or the strength change; the wobble, flicker and band
// of every animation frame are laid over it with a few integer operations per pixel.
struct RetroLayers {
    std::uint64_t picture_hash = 0;
    int width = 0;
    int height = 0;
    bool calm = false;
    int strength = 0;
    std::uint32_t outside = 0;
    bool valid = false;
    std::vector<std::uint32_t> glowed;  // 0xFFRRGGBB, picture with its glow
    std::vector<std::uint16_t> keep;    // 0..256: share of the light that passes the vignette and scanlines
};

std::uint64_t hash_pixels(const std::uint32_t* pixels, std::size_t count) {
    std::uint64_t hash = 1469598103934665603ull;
    std::size_t index = 0;
    for (; index + 1 < count; index += 2) {  // two pixels per step
        std::uint64_t pair = (static_cast<std::uint64_t>(pixels[index]) << 32) | pixels[index + 1];
        hash = (hash ^ pair) * 1099511628211ull;
        hash ^= hash >> 29;
    }
    if (index < count) {
        hash = (hash ^ pixels[index]) * 1099511628211ull;
    }
    return hash;
}

void build_layers(RetroLayers& layers, const PixelCanvas& canvas, bool calm, float strength, std::uint32_t outside) {
    int width = canvas.width();
    int height = canvas.height();
    std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    std::vector<Rgb8> glow = blurred_copy(canvas);
    layers.glowed.resize(count);
    layers.keep.resize(count);
    VignetteShape shape = vignette_shape(width, height);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            std::size_t index = static_cast<std::size_t>(y * width + x);
            layers.glowed[index] = pack(glowing(unpack(canvas.pixels()[index]), glow[index]));
            layers.keep[index] = static_cast<std::uint16_t>(std::lround((1.0f - darkness_at(x, y, shape, calm, strength)) * 256.0f));
        }
    }
    layers.outside = outside;
}

}  // namespace

void apply_retro_effect(PixelCanvas& canvas, const SceneView& scene) {
    static RetroLayers layers;  // the one window of the program; a changed picture rebuilds it
    int width = canvas.width();
    int height = canvas.height();
    std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    bool calm = scene.theme.effect == ScreenEffect::Crt;
    RetroMotion motion = calm ? RetroMotion{} : retro_motion(scene.effect_time_ms);
    int strength = scene.theme.effect_strength;
    std::uint32_t outside = pack(unpack(pack_color(color_from_rgb(outer_color(scene.theme)))));
    std::uint64_t hash = hash_pixels(canvas.pixels(), count);
    if (!layers.valid || layers.picture_hash != hash || layers.width != width || layers.height != height ||
        layers.calm != calm || layers.strength != strength || layers.outside != outside) {
        build_layers(layers, canvas, calm, static_cast<float>(strength) / 100.0f, outside);
        layers.picture_hash = hash;
        layers.width = width;
        layers.height = height;
        layers.calm = calm;
        layers.strength = strength;
        layers.valid = true;
    }
    int shift_x = static_cast<int>(std::lround(motion.shift_x));
    int shift_y = static_cast<int>(std::lround(motion.shift_y));
    int flicker_keep = static_cast<int>(std::lround((1.0f - motion.flicker_alpha) * 256.0f));  // 0..256
    std::uint32_t* target = canvas.mutable_pixels();
    for (int y = 0; y < height; ++y) {
        int white = static_cast<int>(std::lround(kByteMax * (calm ? 0.0f : band_light_at(y, height, motion.band_position))));
        int source_y = y - shift_y;
        std::uint32_t* out_row = target + static_cast<std::size_t>(y) * static_cast<std::size_t>(width);
        const std::uint16_t* keep_row = layers.keep.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(width);
        bool row_inside = source_y >= 0 && source_y < height;
        const std::uint32_t* source_row =
            row_inside ? layers.glowed.data() + static_cast<std::size_t>(source_y) * static_cast<std::size_t>(width) : nullptr;
        // The columns that show the (shifted) picture; before and after them the frame color shows.
        int first = row_inside ? std::clamp(shift_x, 0, width) : width;
        int last = row_inside ? std::clamp(width + shift_x, 0, width) : width;
        for (int x = 0; x < width; ++x) {
            std::uint32_t color = (x >= first && x < last) ? source_row[x - shift_x] : layers.outside;
            std::uint32_t factor = (static_cast<std::uint32_t>(keep_row[x]) * static_cast<std::uint32_t>(flicker_keep)) >> 8;  // 0..256
            std::uint32_t red = std::min<std::uint32_t>(255, (((color >> 16) & 0xFF) * factor >> 8) + static_cast<std::uint32_t>(white));
            std::uint32_t green = std::min<std::uint32_t>(255, (((color >> 8) & 0xFF) * factor >> 8) + static_cast<std::uint32_t>(white));
            std::uint32_t blue = std::min<std::uint32_t>(255, ((color & 0xFF) * factor >> 8) + static_cast<std::uint32_t>(white));
            out_row[x] = 0xFF000000u | (red << 16) | (green << 8) | blue;
        }
    }
}

}  // namespace witty
