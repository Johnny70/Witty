// MODULE: settings_ui/settings_model
// RESPONSIBILITY: What the settings window knows, without any window system: file text, category, search, selection, themes and the message line.
// DEPENDS ON: config/config_watcher.h, config/setting_schema.h, config/settings_view.h, config/theme_catalog.h
// EXPOSES: SettingsModel
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "config/config_watcher.h"
#include "config/setting_schema.h"
#include "config/theme_catalog.h"

namespace witty {

class SettingsModel {
public:
    // Reads witty.conf at `config_path` and the themes folder next to it at once.
    explicit SettingsModel(const std::filesystem::path& config_path);

    const std::filesystem::path& config_path() const { return config_path_; }
    const std::vector<SettingSpec>& specs() const { return specs_; }
    const std::vector<SettingCategory>& categories() const { return categories_; }
    int category() const { return category_; }
    const std::string& search() const { return search_; }
    const std::vector<int>& shown() const { return shown_; }  // spec indexes, one per row
    int selected() const { return selected_; }                // spec index, -1 = none
    const std::vector<CatalogTheme>& catalog() const { return catalog_; }
    bool editable() const { return editable_; }               // false: witty.conf could not be read
    const std::string& message() const { return message_; }
    bool message_is_error() const { return message_is_error_; }
    // True when the Theme category stands in for the list (and no search is active).
    bool gallery_visible() const;

    void set_category(int position);
    void set_search(const std::string& query);
    void select(int spec_index);

    // The value Witty uses for `spec_index` now (see setting_value_text).
    std::string value_of(int spec_index) const;
    bool is_changed(int spec_index) const;
    std::string current_theme() const;

    // Sets the selected setting (empty text resets a text or color setting) and saves witty.conf.
    // False, with the reason in message(), when it is refused or cannot be written.
    bool apply_value(const std::string& text);
    bool reset_selected();
    bool choose_theme(const std::string& name);

    // Reads witty.conf and the themes folder again. Returns true when the file changed since the last
    // call (someone else saved it); our own saves are not news.
    bool reload_if_changed();
    void reload();
    void show_note();  // the "takes effect ..." line for the selected setting

private:
    bool commit(const std::string& new_text);
    void set_message(const std::string& text, bool is_error);
    void rebuild_rows();

    std::filesystem::path config_path_;
    ConfigWatcher watcher_;
    std::string file_text_;
    bool editable_ = true;
    std::vector<SettingSpec> specs_ = all_settings();
    std::vector<SettingCategory> categories_;
    int category_ = 0;
    std::string search_;
    std::vector<int> shown_;
    int selected_ = -1;
    std::vector<CatalogTheme> catalog_;
    std::string message_;
    bool message_is_error_ = false;
};

}  // namespace witty
