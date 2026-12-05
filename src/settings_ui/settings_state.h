// MODULE: settings_ui/settings_state
// RESPONSIBILITY: Everything the settings window remembers: its controls, the file text and which setting is selected.
// DEPENDS ON: config/config_watcher.h, config/setting_schema.h, config/theme_catalog.h, Win32
// EXPOSES: ControlId, SettingsState, UpdateGuard
#pragma once

#include <windows.h>

#include <filesystem>
#include <string>
#include <vector>

#include "config/config_watcher.h"
#include "config/setting_schema.h"
#include "config/theme_catalog.h"

namespace witty {

enum ControlId : int {
    kSearchId = 100,
    kCategoriesId,
    kListId,
    kCheckboxId,
    kChoiceId,
    kEditId,
    kSwatchId,
    kResetId,
    kGalleryId,
    kThemesFolderId,
};

struct SettingsState {
    explicit SettingsState(const std::filesystem::path& path) : config_path(path), watcher(path) {}

    std::filesystem::path config_path;
    ConfigWatcher watcher;
    std::string file_text;               // witty.conf as last read or written by this window
    bool editable = true;                // false when witty.conf could not be read
    std::vector<SettingSpec> specs = all_settings();
    std::vector<int> shown;              // indexes into `specs`, one per row of the list
    int selected = -1;                   // index into `specs`, -1 = nothing selected
    bool updating = false;               // true while the program (not the user) changes controls
    bool message_is_error = false;
    bool gallery_visible = false;        // true: the theme gallery stands in for the list and the editor
    std::vector<CatalogTheme> catalog;   // the themes shown in the gallery, one card each

    HWND window = nullptr;
    HWND search = nullptr;
    HWND categories = nullptr;
    HWND list = nullptr;
    HWND title = nullptr;
    HWND description = nullptr;
    HWND checkbox = nullptr;
    HWND choice = nullptr;
    HWND edit = nullptr;
    HWND swatch = nullptr;
    HWND reset = nullptr;
    HWND message = nullptr;
    HWND gallery = nullptr;
    HWND themes_hint = nullptr;
    HWND themes_folder_button = nullptr;
    HFONT font = nullptr;
    int dpi = 96;
};

// Sets `updating` for its lifetime so that control notifications caused by the program are ignored.
class UpdateGuard {
public:
    explicit UpdateGuard(SettingsState& state) : state_(state), previous_(state.updating) { state_.updating = true; }
    ~UpdateGuard() { state_.updating = previous_; }
    UpdateGuard(const UpdateGuard&) = delete;
    UpdateGuard& operator=(const UpdateGuard&) = delete;

private:
    SettingsState& state_;
    bool previous_;
};

}  // namespace witty
