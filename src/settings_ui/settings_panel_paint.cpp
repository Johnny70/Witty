// MODULE: settings_ui/settings_panel_paint
// RESPONSIBILITY: Painting of the painted settings window (events are in settings_panel.cpp).
// DEPENDS ON: settings_ui/settings_panel.h, settings_ui/panel_canvas.h, settings_ui/panel_text.h, settings_ui/panel_theme_card.h, theme/hex_color.h
// EXPOSES: see settings_panel.h
#include <algorithm>

#include "settings_ui/panel_canvas.h"
#include "config/settings_view.h"
#include "settings_ui/panel_text.h"
#include "settings_ui/panel_theme_card.h"
#include "settings_ui/settings_panel.h"
#include "theme/hex_color.h"

namespace witty {

namespace {

constexpr Rgb kWindow = {240, 240, 240};
constexpr Rgb kField = {255, 255, 255};
constexpr Rgb kBorder = {160, 160, 160};
constexpr Rgb kText = {20, 20, 20};
constexpr Rgb kDim = {105, 105, 105};
constexpr Rgb kAccent = {0, 120, 215};
constexpr Rgb kOnAccent = {255, 255, 255};
constexpr Rgb kError = {196, 30, 30};
constexpr Rgb kHeader = {225, 225, 225};

std::string shown_value(const SettingSpec& spec, const std::string& value) {
    if (spec.kind == SettingKind::Boolean) {
        return value == "true" ? "On" : "Off";
    }
    return value.empty() ? "(automatic)" : value;
}

std::string shown_state(const SettingSpec& spec, bool changed) {
    if (!changed) {
        return "Default";
    }
    return spec.applies_live ? "Changed" : "Changed - applies after restart";
}

}  // namespace

void SettingsPanel::paint_button(PanelCanvas& canvas, const Rect& rect, const std::string& label, bool enabled) {
    canvas.fill(rect.x, rect.y, rect.width, rect.height, enabled ? Rgb{225, 225, 225} : kWindow);
    canvas.frame(rect.x, rect.y, rect.width, rect.height, enabled ? kBorder : Rgb{200, 200, 200});
    int x = rect.x + (rect.width - canvas.text_width(label)) / 2;
    canvas.text(x, rect.y + (rect.height - canvas.line_height()) / 2, label, enabled ? kText : Rgb{160, 160, 160});
}

void SettingsPanel::paint_text_box(PanelCanvas& canvas, const Rect& rect, const std::string& text, size_t cursor,
                                   bool focused, const std::string& placeholder) {
    canvas.fill(rect.x, rect.y, rect.width, rect.height, kField);
    canvas.frame(rect.x, rect.y, rect.width, rect.height, focused ? kAccent : kBorder, focused ? 2 : 1);
    int pad = metrics_.pad() / 2 + 2;
    int y = rect.y + (rect.height - canvas.line_height()) / 2;
    int room = rect.width - 2 * pad;
    // Scroll sideways so the caret stays inside the box.
    size_t first = 0;
    while (canvas.text_width(text.substr(first, cursor - std::min(cursor, first))) > room - canvas.char_width() && first < cursor) {
        first = next_char_start(text, first);
    }
    if (text.empty()) {
        canvas.text(rect.x + pad, y, placeholder, kDim, false, room);
    } else {
        canvas.text(rect.x + pad, y, text.substr(first), kText, false, room);
    }
    if (focused && caret_on_) {
        int caret_x = rect.x + pad + canvas.text_width(text.substr(first, cursor - first));
        canvas.fill(caret_x, y, 2, canvas.line_height(), kText);
    }
}

void SettingsPanel::paint_search(PanelCanvas& canvas) {
    paint_text_box(canvas, layout_.search, search_text_, search_cursor_, focus_ == PanelFocus::Search, "Search settings");
}

void SettingsPanel::paint_categories(PanelCanvas& canvas) {
    const Rect& area = layout_.categories;
    canvas.fill(area.x, area.y, area.width, area.height, kField);
    canvas.frame(area.x, area.y, area.width, area.height, kBorder);
    for (size_t row = 0; row < model_.categories().size(); ++row) {
        int y = area.y + static_cast<int>(row) * metrics_.row_height();
        bool chosen = model_.search().empty() && static_cast<int>(row) == model_.category();
        if (chosen) {
            canvas.fill(area.x + 1, y, area.width - 2, metrics_.row_height(), kAccent);
        }
        canvas.text(area.x + metrics_.pad(), y + (metrics_.row_height() - canvas.line_height()) / 2,
                    category_title(model_.categories()[row]), chosen ? kOnAccent : kText);
    }
    paint_button(canvas, layout_.conf_button, "Open witty.conf", true);
}

void SettingsPanel::paint_list(PanelCanvas& canvas) {
    const Rect& header = layout_.list_header;
    int name_x = header.x + metrics_.pad();
    int value_x = header.x + header.width * 30 / 100;
    int state_x = header.x + header.width * 52 / 100;
    canvas.fill(header.x, header.y, header.width, header.height, kHeader);
    int header_y = header.y + (header.height - canvas.line_height()) / 2;
    canvas.text(name_x, header_y, "Setting", kDim);
    canvas.text(value_x, header_y, "Value", kDim);
    canvas.text(state_x, header_y, "State", kDim);

    const Rect& list = layout_.list;
    canvas.fill(list.x, list.y, list.width, list.height, kField);
    canvas.set_clip(list.x, list.y, list.width, list.height);
    int row_height = metrics_.row_height();
    for (int row = list_scroll_; row < static_cast<int>(model_.shown().size()); ++row) {
        int y = list.y + (row - list_scroll_) * row_height;
        if (y >= list.bottom()) {
            break;
        }
        int index = model_.shown()[static_cast<size_t>(row)];
        const SettingSpec& spec = model_.specs()[static_cast<size_t>(index)];
        bool chosen = index == model_.selected();
        if (chosen) {
            canvas.fill(list.x, y, list.width, row_height, kAccent);
        }
        Rgb color = chosen ? kOnAccent : kText;
        int text_y = y + (row_height - canvas.line_height()) / 2;
        canvas.text(name_x, text_y, spec.label, color, false, value_x - name_x - metrics_.pad());
        canvas.text(value_x, text_y, shown_value(spec, model_.value_of(index)), color, false, state_x - value_x - metrics_.pad());
        canvas.text(state_x, text_y, shown_state(spec, model_.is_changed(index)), chosen ? kOnAccent : kDim, false,
                    list.right() - state_x - metrics_.pad());
    }
    canvas.clear_clip();
    canvas.frame(list.x, list.y, list.width, list.height, kBorder);
}

void SettingsPanel::paint_editor(PanelCanvas& canvas) {
    const Rect& area = layout_.editor;
    canvas.frame(area.x, area.y, area.width, area.height, kBorder);
    int selected = model_.selected();
    if (selected < 0) {
        canvas.text(area.x + metrics_.pad(), area.y + metrics_.pad(), model_.message(), model_.message_is_error() ? kError : kDim);
        return;
    }
    const SettingSpec& spec = model_.specs()[static_cast<size_t>(selected)];
    EditorRects rects = compute_editor_rects(area, spec, metrics_);
    int x = area.x + metrics_.pad();
    int room = area.width - 2 * metrics_.pad();
    canvas.text(x, rects.title_y, spec.label, kText, true, room);
    std::vector<std::string> lines = wrap_text(spec.description + "  (" + spec.key + ")", static_cast<size_t>(std::max(10, room / canvas.char_width())));
    for (size_t line = 0; line < lines.size() && line < 2; ++line) {
        canvas.text(x, rects.description_y + static_cast<int>(line) * canvas.line_height(), lines[line], kDim, false, room);
    }
    std::string value = model_.value_of(selected);
    Rgb dim = {160, 160, 160};
    if (spec.kind == SettingKind::Boolean) {
        const Rect& box = rects.checkbox;
        int size = canvas.line_height();
        canvas.fill(box.x, box.y + (box.height - size) / 2, size, size, kField);
        canvas.frame(box.x, box.y + (box.height - size) / 2, size, size, model_.editable() ? kText : dim, 1);
        if (value == "true") {
            canvas.fill(box.x + 4, box.y + (box.height - size) / 2 + 4, size - 8, size - 8, model_.editable() ? kAccent : dim);
        }
        canvas.text(box.x + size + metrics_.pad() / 2, box.y + (box.height - size) / 2, "On", model_.editable() ? kText : dim);
    } else if (spec.kind == SettingKind::Choice) {
        for (size_t index = 0; index < rects.choices.size(); ++index) {
            const Rect& button = rects.choices[index];
            bool chosen = spec.choices[index] == value;
            canvas.fill(button.x, button.y, button.width, button.height, chosen ? kAccent : Rgb{225, 225, 225});
            canvas.frame(button.x, button.y, button.width, button.height, kBorder);
            canvas.text(button.x + canvas.char_width(), button.y + (button.height - canvas.line_height()) / 2,
                        spec.choices[index], chosen ? kOnAccent : kText);
        }
    } else {
        paint_text_box(canvas, rects.edit, edit_text_, edit_cursor_, focus_ == PanelFocus::Edit,
                       spec.kind == SettingKind::Color ? "automatic (empty resets)" : "built in (empty resets)");
        Rgb color = {0, 0, 0};
        if (spec.kind == SettingKind::Color) {
            bool known = parse_hex_color(edit_text_, color);
            canvas.fill(rects.swatch.x, rects.swatch.y, rects.swatch.width, rects.swatch.height, known ? color : kWindow);
            canvas.frame(rects.swatch.x, rects.swatch.y, rects.swatch.width, rects.swatch.height, kText);
        }
    }
    paint_button(canvas, rects.reset, "Reset to default", model_.editable() && model_.is_changed(selected));
    canvas.text(x, rects.message_y, model_.message(), model_.message_is_error() ? kError : kDim, false, room);
}

void SettingsPanel::paint_gallery(PanelCanvas& canvas) {
    const Rect& area = layout_.gallery;
    canvas.fill(area.x, area.y, area.width, area.height, kField);
    canvas.set_clip(area.x, area.y, area.width, area.height);
    std::string in_use = model_.current_theme();
    for (size_t index = 0; index < model_.catalog().size(); ++index) {
        Rect slot = {area.x, area.y + static_cast<int>(index) * layout_.card_height - gallery_scroll_, area.width, layout_.card_height};
        if (slot.bottom() < area.y || slot.y > area.bottom()) {
            continue;
        }
        draw_panel_theme_card(canvas, slot, model_.catalog()[index], model_.catalog()[index].name == in_use, kAccent, metrics_);
    }
    canvas.clear_clip();
    canvas.frame(area.x, area.y, area.width, area.height, kBorder);
    const Rect& footer = layout_.gallery_footer;
    int room = footer.width;
    std::vector<std::string> hint = wrap_text(
        "Make your own theme: save a .conf file in the themes folder (the same color lines as witty.conf, for example "
        "\"background #101820\"; the file name is the theme name). It shows up here.",
        static_cast<size_t>(std::max(10, room / canvas.char_width())));
    for (size_t line = 0; line < hint.size() && line < 3; ++line) {
        canvas.text(footer.x, footer.y + static_cast<int>(line) * canvas.line_height(), hint[line], kDim);
    }
    paint_button(canvas, layout_.folder_button, "Open themes folder", true);
    canvas.text(footer.x, layout_.folder_button.bottom() + metrics_.pad() / 2, model_.message(),
                model_.message_is_error() ? kError : kDim, false, room);
}

void SettingsPanel::paint(PixelCanvas& pixels, GlyphSource& font) {
    PanelCanvas canvas(pixels, font);
    canvas.fill(0, 0, width_, height_, kWindow);
    paint_search(canvas);
    paint_categories(canvas);
    if (model_.gallery_visible()) {
        paint_gallery(canvas);
    } else {
        paint_list(canvas);
        paint_editor(canvas);
    }
}

}  // namespace witty
