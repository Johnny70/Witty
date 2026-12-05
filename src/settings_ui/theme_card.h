// MODULE: settings_ui/theme_card
// RESPONSIBILITY: Paint one theme card of the gallery: a small terminal in the theme's own colors with its name and the 16 colors.
// DEPENDS ON: settings_ui/settings_state.h, theme/theme.h
// EXPOSES: blend_colors, draw_theme_card
#pragma once

#include "settings_ui/settings_state.h"
#include "theme/theme.h"

namespace witty {

// `first` mixed with `second`: share 0 gives `first`, share 1 gives `second` (rounded).
Rgb blend_colors(const Rgb& first, const Rgb& second, double share);

// Paints the owner-drawn gallery item `item` (the item number indexes state.catalog). The selected card
// is the theme in use and gets a frame in the system highlight color.
void draw_theme_card(const SettingsState& state, const DRAWITEMSTRUCT& item);

}  // namespace witty
