// MODULE: settings_ui/config_opener
// RESPONSIBILITY: Settings on Linux for now: open witty.conf in the user's editor (the live-reload watcher applies the change).
// DEPENDS ON: config/config_loader.h, log/log.h
// EXPOSES: open_config_in_editor, open_folder
#pragma once

#include <filesystem>

namespace witty {

// Creates `config_path` (and its folder) when it is missing, then starts xdg-open on it. Returns 0 when the
// editor was started, 1 (and logs why) otherwise. An empty path fails.
int open_config_in_editor(const std::filesystem::path& config_path);

// Creates `folder` when it is missing and starts xdg-open on it. Returns 0 when started, 1 (and logs why) otherwise.
int open_folder(const std::filesystem::path& folder);

}  // namespace witty
