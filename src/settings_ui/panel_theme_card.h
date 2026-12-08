// MODULE: settings_ui/panel_theme_card
// RESPONSIBILITY: Paint one theme card of the gallery in the painted settings window: a small terminal in the theme's colors.
// DEPENDS ON: settings_ui/panel_canvas.h, settings_ui/panel_layout.h, config/theme_catalog.h
// EXPOSES: mix_colors, draw_panel_theme_card
#pragma once

#include "config/theme_catalog.h"
#include "settings_ui/panel_canvas.h"
#include "settings_ui/panel_layout.h"

namespace witty {

// `first` mixed with `second`: share 0 gives `first`, share 1 gives `second` (rounded).
Rgb mix_colors(const Rgb& first, const Rgb& second, double share);

// Paints `entry` inside `card` (the card is inset a little): name, "In use", three sample lines with
// selection and cursor, and the 16 colors. The theme in use gets a thick frame in `accent`.
void draw_panel_theme_card(PanelCanvas& canvas, const Rect& card, const CatalogTheme& entry, bool in_use,
                           const Rgb& accent, const PanelMetrics& metrics);

}  // namespace witty
