// MODULE: settings_ui/settings_model
// RESPONSIBILITY: Implementation of the settings model.
// DEPENDS ON: settings_ui/settings_model.h, config/config_saver.h, config/config_text_edit.h, config/custom_themes.h
// EXPOSES: see settings_model.h
#include "settings_ui/settings_model.h"

#include "config/config_saver.h"
#include "config/config_text_edit.h"
#include "config/custom_themes.h"
#include "config/settings_view.h"

namespace witty {

namespace {

constexpr char kDefaultThemeName[] = "campbell";

std::string applies_note(const SettingSpec& spec) {
    return spec.applies_live ? "Takes effect at once in open Witty windows."
                             : "Takes effect the next time Witty starts.";
}

}  // namespace

SettingsModel::SettingsModel(const std::filesystem::path& config_path)
    : config_path_(config_path), watcher_(config_path), categories_(setting_categories()) {
    reload();
    set_category(0);
}

bool SettingsModel::gallery_visible() const {
    return search_.empty() && categories_[static_cast<size_t>(category_)] == SettingCategory::Theme;
}

void SettingsModel::rebuild_rows() {
    if (!search_.empty()) {
        shown_ = settings_matching(specs_, search_);
    } else {
        shown_ = settings_in_category(specs_, categories_[static_cast<size_t>(category_)]);
    }
}

void SettingsModel::set_category(int position) {
    if (position < 0 || position >= static_cast<int>(categories_.size())) {
        return;
    }
    category_ = position;
    search_.clear();
    rebuild_rows();
    select(shown_.empty() ? -1 : shown_[0]);
}

void SettingsModel::set_search(const std::string& query) {
    search_ = query;
    rebuild_rows();
    select(shown_.empty() ? -1 : shown_[0]);
    if (!search_.empty() && shown_.empty()) {
        set_message("No setting matches \"" + search_ + "\".", false);
    }
}

void SettingsModel::select(int spec_index) {
    selected_ = spec_index;
    show_note();
}

void SettingsModel::show_note() {
    if (!editable_) {
        set_message("witty.conf could not be read, so settings cannot be changed (see the log).", true);
    } else if (gallery_visible()) {
        set_message("Click a theme to use it. It takes effect at once in open Witty windows.", false);
    } else if (selected_ >= 0) {
        set_message(applies_note(specs_[static_cast<size_t>(selected_)]), false);
    } else {
        set_message("", false);
    }
}

std::string SettingsModel::value_of(int spec_index) const {
    return setting_value_text(specs_, spec_index, file_text_);
}

bool SettingsModel::is_changed(int spec_index) const {
    return setting_is_changed(specs_[static_cast<size_t>(spec_index)].key, file_text_);
}

std::string SettingsModel::current_theme() const {
    std::string named = value_of(find_setting(specs_, "theme"));
    return find_catalog_theme(catalog_, named).has_value() ? named : kDefaultThemeName;
}

void SettingsModel::set_message(const std::string& text, bool is_error) {
    message_ = text;
    message_is_error_ = is_error;
}

bool SettingsModel::commit(const std::string& new_text) {
    if (!save_config_text(config_path_, new_text)) {
        set_message("Not saved: witty.conf could not be written (see the log).", true);
        return false;
    }
    file_text_ = new_text;
    watcher_.changed();  // our own save is not news
    set_message("Saved. " + applies_note(specs_[static_cast<size_t>(selected_)]), false);
    return true;
}

bool SettingsModel::apply_value(const std::string& text) {
    if (!editable_ || selected_ < 0) {
        return false;
    }
    const SettingSpec& spec = specs_[static_cast<size_t>(selected_)];
    if (text.empty() && (spec.kind == SettingKind::Text || spec.kind == SettingKind::Color)) {
        return reset_selected();
    }
    TextEdit edit = with_setting_value(file_text_, spec.key, text);
    if (!edit.error.empty()) {
        set_message("Not saved: " + edit.error, true);
        return false;
    }
    return commit(edit.text);
}

bool SettingsModel::reset_selected() {
    if (!editable_ || selected_ < 0) {
        return false;
    }
    TextEdit edit = without_setting(file_text_, specs_[static_cast<size_t>(selected_)].key);
    if (!edit.error.empty()) {
        set_message("Not saved: " + edit.error, true);
        return false;
    }
    return commit(edit.text);
}

bool SettingsModel::choose_theme(const std::string& name) {
    selected_ = find_setting(specs_, "theme");
    if (!apply_value(name)) {
        return false;
    }
    int overriding = 0;
    for (const SettingSpec& spec : specs_) {
        if (spec.kind == SettingKind::Color && setting_is_changed(spec.key, file_text_)) {
            ++overriding;
        }
    }
    if (overriding > 0) {
        set_message("Saved. " + std::to_string(overriding) +
                        " color line(s) of your own in witty.conf still change this theme (see Colors).", false);
    }
    return true;
}

void SettingsModel::reload() {
    bool readable = false;
    std::string text = read_config_text(config_path_, readable);
    editable_ = readable;
    if (readable) {
        file_text_ = text;
    }
    catalog_ = build_theme_catalog(load_custom_themes(themes_folder_for(config_path_)));
}

bool SettingsModel::reload_if_changed() {
    if (!watcher_.changed()) {
        return false;
    }
    reload();
    show_note();
    return true;
}

}  // namespace witty
