// MODULE: app/new_window
// RESPONSIBILITY: Start another Witty window as a separate process.
// DEPENDS ON: log/log.h
// EXPOSES: launch_new_window, launch_settings_window
#pragma once

namespace witty {

// Runs this program again. Returns false (and logs) when the process cannot be started.
bool launch_new_window();

// Runs this program again with --settings, which shows only the settings window.
bool launch_settings_window();

}  // namespace witty
