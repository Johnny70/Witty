// MODULE: theme/theme
// RESPONSIBILITY: The colors a terminal shows: default text, background and the 16 ANSI colors.
// DEPENDS ON: standard library
// EXPOSES: Rgb, AnsiColors, Theme, kCampbellAnsi, outer_color, default_theme
#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace witty {

struct Rgb {
    std::uint8_t red;
    std::uint8_t green;
    std::uint8_t blue;

    bool operator==(const Rgb&) const = default;
};

using AnsiColors = std::array<Rgb, 16>;

// The Windows Terminal "Campbell" colors: the default theme.
inline constexpr AnsiColors kCampbellAnsi = {{
    {12, 12, 12},    {197, 15, 31},  {19, 161, 14},  {193, 156, 0},
    {0, 55, 218},    {136, 23, 152}, {58, 150, 221}, {204, 204, 204},
    {118, 118, 118}, {231, 72, 86},  {22, 198, 12},  {249, 241, 165},
    {59, 120, 255},  {180, 0, 158},  {97, 214, 214}, {242, 242, 242},
}};

// None: flat. Crawl: tilted away like the Star Wars opening crawl. Retro: glowing, flickering old CRT screen.
// Crt: a calm monitor or TV (soft glow, scanlines, darker corners, no flicker or wobble).
enum class ScreenEffect { None, Crawl, Retro, Crt };

struct Theme {
    Rgb foreground = {204, 204, 204};
    Rgb background = {12, 12, 12};
    AnsiColors ansi = kCampbellAnsi;
    // Unset = the built-in look: the cursor and the selection swap the cell colors.
    std::optional<Rgb> cursor;
    std::optional<Rgb> selection_background;
    std::optional<Rgb> selection_foreground;
    // How the whole window is drawn (see render/crawl_painter.h and render/retro_painter.h).
    ScreenEffect effect = ScreenEffect::None;
    // A frame around the terminal like the border of an 8-bit computer: `border_share` of the window's shorter side
    // on every edge, in the color `border`. 0 = no border (the background reaches the window edge).
    Rgb border = {0, 0, 0};
    float border_share = 0.0f;
    // How strong the effect is in percent, 100 = as designed: the tilt of Crawl, the scanlines and dark corners of
    // Retro and Crt.
    int effect_strength = 100;
};

// The color of the window outside the panes: the border when the theme has one, else the background.
inline const Rgb& outer_color(const Theme& theme) { return theme.border_share > 0.0f ? theme.border : theme.background; }

inline Theme default_theme() { return Theme{}; }

}  // namespace witty
