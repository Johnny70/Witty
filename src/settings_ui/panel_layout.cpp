// MODULE: settings_ui/panel_layout
// RESPONSIBILITY: Implementation of the layout of the painted settings window.
// DEPENDS ON: settings_ui/panel_layout.h, settings_ui/panel_text.h
// EXPOSES: see panel_layout.h
#include "settings_ui/panel_layout.h"

#include <algorithm>

namespace witty {

PanelLayout compute_layout(int width, int height, const PanelMetrics& m) {
    PanelLayout layout;
    int pad = m.pad();
    int line = m.line_height;
    layout.search = {pad, pad, width - 2 * pad, line * 9 / 5};
    int top = layout.search.bottom() + pad;
    int left_width = m.char_width * 18;
    layout.conf_button = {pad, height - pad - line * 9 / 5, left_width, line * 9 / 5};
    layout.categories = {pad, top, left_width, std::max(0, layout.conf_button.y - pad - top)};
    int pane_x = pad + left_width + pad;
    int pane_width = std::max(0, width - pane_x - pad);
    int pane_height = std::max(0, height - top - pad);

    int editor_height = line * 11;
    layout.list_header = {pane_x, top, pane_width, m.row_height()};
    int list_top = layout.list_header.bottom();
    layout.list = {pane_x, list_top, pane_width, std::max(0, top + pane_height - editor_height - pad - list_top)};
    layout.editor = {pane_x, layout.list.bottom() + pad, pane_width, editor_height};

    int footer_height = line * 7;
    layout.gallery_footer = {pane_x, top + std::max(0, pane_height - footer_height), pane_width, footer_height};
    layout.gallery = {pane_x, top, pane_width, std::max(0, layout.gallery_footer.y - pad - top)};
    layout.folder_button = {pane_x, layout.gallery_footer.y + line * 16 / 5, m.char_width * 22, line * 9 / 5};
    layout.card_height = line * 11 / 2;
    return layout;
}

EditorRects compute_editor_rects(const Rect& editor, const SettingSpec& spec, const PanelMetrics& m) {
    EditorRects rects;
    int pad = m.pad();
    int line = m.line_height;
    int x = editor.x + pad;
    rects.title_y = editor.y + pad;
    rects.description_y = rects.title_y + line * 3 / 2;
    int control_y = editor.y + line * 4 + pad;
    int control_height = line * 9 / 5;
    if (spec.kind == SettingKind::Boolean) {
        rects.checkbox = {x, control_y, m.char_width * 8, control_height};
    } else if (spec.kind == SettingKind::Choice) {
        int button_x = x;
        for (const std::string& choice : spec.choices) {
            int width = (static_cast<int>(choice.size()) + 2) * m.char_width;
            rects.choices.push_back({button_x, control_y, width, control_height});
            button_x += width + pad / 2;
        }
    } else {
        int swatch = spec.kind == SettingKind::Color ? control_height : 0;
        int edit_width = std::min(m.char_width * 36, std::max(0, editor.width - 2 * pad - swatch - pad));
        rects.edit = {x, control_y, edit_width, control_height};
        if (swatch > 0) {
            rects.swatch = {x + edit_width + pad / 2, control_y, swatch, control_height};
        }
    }
    rects.reset = {x, control_y + control_height + pad, m.char_width * 18, control_height};
    rects.message_y = editor.bottom() - pad - line;
    return rects;
}

}  // namespace witty
