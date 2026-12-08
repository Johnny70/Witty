// MODULE: settings_ui/sdl_settings_window
// RESPONSIBILITY: The settings window on Linux: an SDL window that shows a SettingsPanel and feeds it events.
// DEPENDS ON: settings_ui/settings_panel.h, render/freetype_font.h, render/font_locator_posix.h, render/sdl_presenter.h, SDL2
// EXPOSES: run_sdl_settings_window
#pragma once

#include <filesystem>

namespace witty {

// Opens the settings window for the witty.conf at `config_path` and runs until it is closed.
// Returns 0, or 1 (and logs why) when the window or the font cannot be created.
int run_sdl_settings_window(const std::filesystem::path& config_path);

}  // namespace witty
