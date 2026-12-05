# src/paths

**Responsibility:** Where Witty keeps its files on this platform.

**Contents:** `app_data_folder.h` (`app_data_file_path`), `app_data_folder_windows.cpp` (%APPDATA%\Witty), `app_data_folder_posix.cpp` ($XDG_CONFIG_HOME/witty, else ~/.config/witty), `user_folders.h` (own executable, temp folder, home folder), `user_folders_windows.cpp`, `user_folders_posix.cpp` (/proc/self/exe, getpid, temp, $HOME).

**Allowed dependencies:** standard library and the platform API; no other Witty module.

**Types:** every path is a `std::filesystem::path` (not a string), so Windows keeps UTF-16 inside and callers never convert; the config, session and welcome modules take the same type.

`app_state_file_path` names files of state that is not configuration (the session): Windows uses the same folder as `app_data_file_path`, Linux uses `$XDG_STATE_HOME/witty`, else `~/.local/state/witty`.
