// MODULE: vt/palette
// RESPONSIBILITY: Implementation of the 256-color palette.
// DEPENDS ON: vt/palette.h
// EXPOSES: see palette.h
#include "vt/palette.h"

namespace witty {

namespace {

constexpr std::uint8_t kCubeLevels[6] = {0, 95, 135, 175, 215, 255};

Color from_rgb(std::uint8_t red, std::uint8_t green, std::uint8_t blue) {
    Color color;
    color.is_default = false;
    color.red = red;
    color.green = green;
    color.blue = blue;
    return color;
}

}  // namespace

Color palette_color(int index, const AnsiColors& ansi) {
    if (index < 0 || index > 255) {
        return Color{};
    }
    if (index < 16) {
        const Rgb& base = ansi[static_cast<size_t>(index)];
        return from_rgb(base.red, base.green, base.blue);
    }
    if (index < 232) {
        int cube_index = index - 16;
        return from_rgb(kCubeLevels[cube_index / 36], kCubeLevels[(cube_index / 6) % 6],
                        kCubeLevels[cube_index % 6]);
    }
    std::uint8_t gray = static_cast<std::uint8_t>(8 + 10 * (index - 232));
    return from_rgb(gray, gray, gray);
}

}  // namespace witty
