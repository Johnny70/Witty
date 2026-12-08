// MODULE: settings_ui/settings_panel
// RESPONSIBILITY: Implementation of the events of the painted settings window (painting is in settings_panel_paint.cpp).
// DEPENDS ON: settings_ui/settings_panel.h, settings_ui/panel_text.h
// EXPOSES: see settings_panel.h
#include "settings_ui/settings_panel.h"

#include <algorithm>

#include "settings_ui/panel_text.h"

namespace witty {

void SettingsPanel::resize(int width, int height, const PanelMetrics& metrics) {
    width_ = width;
    height_ = height;
    metrics_ = metrics;
    layout_ = compute_layout(width, height, metrics);
    clamp_scroll();
    load_edit_text();
    repaint_ = true;
}

int SettingsPanel::visible_rows() const { return std::max(1, layout_.list.height / metrics_.row_height()); }

void SettingsPanel::clamp_scroll() {
    int rows = static_cast<int>(model_.shown().size());
    list_scroll_ = std::max(0, std::min(list_scroll_, rows - visible_rows()));
    int total = static_cast<int>(model_.catalog().size()) * layout_.card_height;
    gallery_scroll_ = std::max(0, std::min(gallery_scroll_, total - layout_.gallery.height));
}

void SettingsPanel::ensure_selected_visible() {
    for (size_t row = 0; row < model_.shown().size(); ++row) {
        if (model_.shown()[row] == model_.selected()) {
            int position = static_cast<int>(row);
            if (position < list_scroll_) {
                list_scroll_ = position;
            } else if (position >= list_scroll_ + visible_rows()) {
                list_scroll_ = position - visible_rows() + 1;
            }
        }
    }
    clamp_scroll();
}

void SettingsPanel::load_edit_text() {
    int selected = model_.selected();
    bool typed = selected >= 0 && !model_.gallery_visible() &&
                 model_.specs()[static_cast<size_t>(selected)].kind != SettingKind::Boolean &&
                 model_.specs()[static_cast<size_t>(selected)].kind != SettingKind::Choice;
    edit_text_ = typed ? model_.value_of(selected) : "";
    edit_cursor_ = edit_text_.size();
}

void SettingsPanel::after_model_change() {
    if (focus_ != PanelFocus::Edit) {
        load_edit_text();
    }
    repaint_ = true;
}

void SettingsPanel::leave_edit() {
    if (focus_ != PanelFocus::Edit) {
        return;
    }
    focus_ = PanelFocus::None;
    if (edit_text_ != model_.value_of(model_.selected())) {
        model_.apply_value(edit_text_);
    }
    load_edit_text();
    repaint_ = true;
}

void SettingsPanel::move_selection(int step) {
    const std::vector<int>& shown = model_.shown();
    if (shown.empty() || model_.gallery_visible()) {
        return;
    }
    size_t position = 0;
    for (size_t row = 0; row < shown.size(); ++row) {
        position = shown[row] == model_.selected() ? row : position;
    }
    int target = std::max(0, std::min(static_cast<int>(shown.size()) - 1, static_cast<int>(position) + step));
    model_.select(shown[static_cast<size_t>(target)]);
    ensure_selected_visible();
    after_model_change();
}

bool SettingsPanel::click_gallery(int x, int y) {
    if (layout_.folder_button.contains(x, y)) {
        if (open_themes_folder) {
            open_themes_folder();
        }
        return true;
    }
    if (layout_.gallery.contains(x, y)) {
        size_t card = static_cast<size_t>((y - layout_.gallery.y + gallery_scroll_) / layout_.card_height);
        if (card < model_.catalog().size()) {
            model_.choose_theme(model_.catalog()[card].name);
        }
        return true;
    }
    return false;
}

bool SettingsPanel::click_editor(int x, int y) {
    int selected = model_.selected();
    if (selected < 0 || !layout_.editor.contains(x, y)) {
        return false;
    }
    const SettingSpec& spec = model_.specs()[static_cast<size_t>(selected)];
    EditorRects rects = compute_editor_rects(layout_.editor, spec, metrics_);
    if (rects.checkbox.contains(x, y)) {
        model_.apply_value(model_.value_of(selected) == "true" ? "false" : "true");
    }
    for (size_t index = 0; index < rects.choices.size(); ++index) {
        if (rects.choices[index].contains(x, y)) {
            model_.apply_value(spec.choices[index]);
        }
    }
    if (rects.edit.contains(x, y) && model_.editable()) {
        focus_ = PanelFocus::Edit;
        int column = (x - rects.edit.x - metrics_.pad() / 2) / metrics_.char_width;
        size_t position = 0;
        for (int step = 0; step < column && position < edit_text_.size(); ++step) {
            position = next_char_start(edit_text_, position);
        }
        edit_cursor_ = position;
    }
    if (rects.reset.contains(x, y)) {
        model_.reset_selected();
    }
    return true;
}

void SettingsPanel::mouse_down(int x, int y) {
    if (focus_ == PanelFocus::Edit) {
        int selected = model_.selected();
        bool inside_edit = selected >= 0 && !model_.gallery_visible() &&
                           compute_editor_rects(layout_.editor, model_.specs()[static_cast<size_t>(selected)], metrics_)
                               .edit.contains(x, y);
        if (!inside_edit) {
            leave_edit();
        }
    }
    if (layout_.search.contains(x, y)) {
        focus_ = PanelFocus::Search;
        search_cursor_ = search_text_.size();
    } else if (layout_.categories.contains(x, y)) {
        size_t row = static_cast<size_t>((y - layout_.categories.y) / metrics_.row_height());
        search_text_.clear();
        search_cursor_ = 0;
        if (row < model_.categories().size()) {
            model_.set_category(static_cast<int>(row));
            list_scroll_ = 0;
            gallery_scroll_ = 0;
        }
        focus_ = PanelFocus::None;
    } else if (layout_.conf_button.contains(x, y)) {
        if (open_conf_file) {
            open_conf_file();
        }
    } else if (model_.gallery_visible()) {
        click_gallery(x, y);
    } else if (layout_.list.contains(x, y)) {
        size_t row = static_cast<size_t>((y - layout_.list.y) / metrics_.row_height() + list_scroll_);
        if (row < model_.shown().size()) {
            model_.select(model_.shown()[row]);
        }
        focus_ = PanelFocus::None;
    } else {
        click_editor(x, y);
    }
    after_model_change();
}

void SettingsPanel::wheel(int x, int y, int lines) {
    if (model_.gallery_visible() && layout_.gallery.contains(x, y)) {
        gallery_scroll_ += lines * layout_.card_height / 2;
    } else if (layout_.list.contains(x, y)) {
        list_scroll_ += lines;
    }
    clamp_scroll();
    repaint_ = true;
}

void SettingsPanel::edit_key(std::string& text, size_t& cursor, PanelKey key) {
    cursor = std::min(cursor, text.size());
    if (key == PanelKey::Backspace && cursor > 0) {
        size_t start = previous_char_start(text, cursor);
        text.erase(start, cursor - start);
        cursor = start;
    } else if (key == PanelKey::Delete && cursor < text.size()) {
        text.erase(cursor, next_char_start(text, cursor) - cursor);
    } else if (key == PanelKey::Left) {
        cursor = previous_char_start(text, cursor);
    } else if (key == PanelKey::Right) {
        cursor = next_char_start(text, cursor);
    } else if (key == PanelKey::Home) {
        cursor = 0;
    } else if (key == PanelKey::End) {
        cursor = text.size();
    }
}

void SettingsPanel::key(PanelKey key) {
    caret_on_ = true;
    repaint_ = true;
    if (focus_ == PanelFocus::Edit) {
        if (key == PanelKey::Enter) {
            leave_edit();
        } else if (key == PanelKey::Escape) {
            focus_ = PanelFocus::None;
            load_edit_text();
        } else {
            edit_key(edit_text_, edit_cursor_, key);
        }
        return;
    }
    if (focus_ == PanelFocus::Search && (key == PanelKey::Backspace || key == PanelKey::Delete || key == PanelKey::Left ||
                                         key == PanelKey::Right || key == PanelKey::Home || key == PanelKey::End)) {
        edit_key(search_text_, search_cursor_, key);
        model_.set_search(search_text_);
        list_scroll_ = 0;
        after_model_change();
        return;
    }
    if (key == PanelKey::Escape && focus_ == PanelFocus::Search) {
        search_text_.clear();
        search_cursor_ = 0;
        model_.set_search("");
        focus_ = PanelFocus::None;
    } else if (key == PanelKey::Tab) {
        focus_ = focus_ == PanelFocus::Search ? PanelFocus::None : PanelFocus::Search;
        search_cursor_ = search_text_.size();
    } else if (key == PanelKey::Up || key == PanelKey::Down) {
        move_selection(key == PanelKey::Up ? -1 : 1);
    } else if (key == PanelKey::PageUp || key == PanelKey::PageDown) {
        move_selection((key == PanelKey::PageUp ? -1 : 1) * visible_rows());
    } else if (key == PanelKey::Enter && focus_ == PanelFocus::Search) {
        focus_ = PanelFocus::None;
    }
    after_model_change();
}

void SettingsPanel::text_input(const std::string& text) {
    std::string clean = sanitize_line(text);
    caret_on_ = true;
    repaint_ = true;
    if (focus_ == PanelFocus::Edit) {
        edit_text_.insert(std::min(edit_cursor_, edit_text_.size()), clean);
        edit_cursor_ = std::min(edit_cursor_, edit_text_.size() - clean.size()) + clean.size();
    } else if (focus_ == PanelFocus::Search) {
        search_text_.insert(std::min(search_cursor_, search_text_.size()), clean);
        search_cursor_ = std::min(search_cursor_, search_text_.size() - clean.size()) + clean.size();
        model_.set_search(search_text_);
        list_scroll_ = 0;
        after_model_change();
    }
}

void SettingsPanel::tick() {
    if (focus_ != PanelFocus::None) {
        caret_on_ = !caret_on_;
        repaint_ = true;
    }
    if (model_.reload_if_changed()) {
        clamp_scroll();
        after_model_change();
    }
}

bool SettingsPanel::take_repaint() {
    bool needed = repaint_;
    repaint_ = false;
    return needed;
}

}  // namespace witty
