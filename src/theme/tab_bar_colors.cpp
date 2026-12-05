// MODULE: theme/tab_bar_colors
// RESPONSIBILITY: Implementation of tab_bar_colors.
// DEPENDS ON: theme/tab_bar_colors.h
// EXPOSES: see tab_bar_colors.h
#include "theme/tab_bar_colors.h"

namespace witty {

namespace {

constexpr double kBarMix = 0.08;           // share of the text color in the strip behind the tabs
constexpr double kInactiveTabMix = 0.16;   // share of the text color in an inactive tab
constexpr double kInactiveTextMix = 0.85;  // share of the text color in the label of an inactive tab

std::uint8_t mix_channel(std::uint8_t from, std::uint8_t to, double share) {
    return static_cast<std::uint8_t>(from + (to - from) * share + 0.5);
}

Rgb mix(const Rgb& from, const Rgb& to, double share) {
    return Rgb{mix_channel(from.red, to.red, share), mix_channel(from.green, to.green, share),
               mix_channel(from.blue, to.blue, share)};
}

}  // namespace

TabBarColors tab_bar_colors(const Theme& theme) {
    TabBarColors colors;
    colors.bar = mix(theme.background, theme.foreground, kBarMix);
    colors.inactive_tab = mix(theme.background, theme.foreground, kInactiveTabMix);
    colors.active_tab = theme.background;
    colors.active_text = theme.foreground;
    colors.inactive_text = mix(colors.inactive_tab, theme.foreground, kInactiveTextMix);
    return colors;
}

}  // namespace witty
