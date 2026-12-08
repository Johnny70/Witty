// MODULE: settings_ui/panel_layout
// RESPONSIBILITY: Where everything sits in the painted settings window, from the window size and the font size (pure arithmetic).
// DEPENDS ON: config/setting_schema.h
// EXPOSES: Rect, PanelMetrics, PanelLayout, EditorRects, compute_layout, compute_editor_rects
#pragma once

#include <vector>

#include "config/setting_schema.h"

namespace witty {

struct Rect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    bool contains(int px, int py) const { return px >= x && px < x + width && py >= y && py < y + height; }
    int right() const { return x + width; }
    int bottom() const { return y + height; }
};

// The font decides every size: one character cell is `char_width` x `line_height` pixels.
struct PanelMetrics {
    int char_width = 8;
    int line_height = 16;
    int pad() const { return line_height / 2 + 2; }
    int row_height() const { return line_height * 17 / 10; }
};

struct PanelLayout {
    Rect search;
    Rect categories;      // the column with one row per category
    Rect conf_button;     // "Open witty.conf" under the categories
    Rect list_header;
    Rect list;            // the rows of the settings list
    Rect editor;          // under the list
    Rect gallery;         // theme cards (instead of list and editor)
    Rect gallery_footer;  // hint, folder button and message under the cards
    Rect folder_button;
    int card_height = 0;
};

PanelLayout compute_layout(int width, int height, const PanelMetrics& metrics);

// The controls inside the editor area for one setting (only the ones its kind uses are non-empty).
struct EditorRects {
    int title_y = 0;
    int description_y = 0;
    int message_y = 0;
    Rect checkbox;
    Rect edit;
    Rect swatch;
    Rect reset;
    std::vector<Rect> choices;  // one button per choice
};

EditorRects compute_editor_rects(const Rect& editor, const SettingSpec& spec, const PanelMetrics& metrics);

}  // namespace witty
