# src/welcome

**Responsibility:** Everything the welcome screen needs: its text, its pixel art, the usage bars, the measured system values and the rule for when it opens.

**Contents:**
- `terminal_text.*` (truecolor codes, the cyan - violet - orange gradient, visible width of text with escape sequences)
- `pixel_art.*` (the "Witty" title and the invader as colored half-block-free pixels, two columns per pixel)
- `stat_bars.*` (CPU/RAM/GPU bar lines and their value texts)
- `welcome_text.*` (the whole screen for a given width: wide >= 100 columns keeps a logo margin of 18 x 9 cells free, narrower stacks everything, < 50 columns has no art or box)
- `welcome_usage.*` (the three usage bar lines and the text that redraws them in place with relative cursor moves)
- `welcome_facts.h` (the values the screen shows, including the number of code lines)
- `cpu_percent.*` (CPU load from two samples; portable)
- `system_stats.*` and `gpu_load.*` (CPU from `GetSystemTimes`, RAM from `GlobalMemoryStatusEx`, GPU from the PDH counter `GPU Engine(*engtype_3D)`; about 250 ms; a value that cannot be measured is logged and shown as n/a)
- `welcome_policy.*` (`startup_screen` first_time / always / never, and the marker file `%APPDATA%\Witty\welcome-shown`)

**How it reaches the screen:** `witty.exe --welcome` (see `src/main.cpp`, `src/ctl/welcome_screen`) attaches to the console of its parent and prints the text from inside the pane, so ConPTY and the shell agree on the cursor. Witty starts the first tab, or a tab opened with Ctrl+Shift+F1 or `show-welcome`, as `cmd /c "start /wait witty.exe --welcome & <shell>"`.

**Live bars:** after printing, `witty --welcome` starts `witty.exe --welcome-live <pid>` (`ctl/live_usage`) and exits, so the shell starts at once. The live process stays attached to the pane console, finds the bars on the visible screen by their CPU/RAM/GPU labels and rewrites them about every 250 ms with one atomic save-cursor/move/write/restore-cursor piece of text, so typing is not disturbed. When the bars scroll out of the window, are cleared or the console is resized it ends, and it also ends when the shell has ended. `wittyctl welcome` prints without live bars.

**Code lines:** counted by CMake over `src/*.cpp` and `src/*.h` when it configures, passed to `ctl/welcome_screen.cpp` as `WITTY_CODE_LINES`; re-run CMake to refresh it.

**Allowed dependencies:** `config/config.h` (policy only), `log/`, Win32 and PDH. No dependency on `app/`, `window/` or `render/`.

**Linux:** the screen is printed by `witty --welcome` (`ctl/welcome_screen_posix.cpp`, stdout and the width from the terminal) and the tab runs `/bin/sh -c "<witty> --welcome; exec <shell>"` (`app/welcome_command_posix.cpp`; refused, with a log line, when a path has other characters than letters, digits and `/._-+@:,`). CPU comes from `/proc/stat` (two samples), RAM from `/proc/meminfo` (`system_stats_posix.cpp`), the GPU from the amdgpu counter `gpu_busy_percent` or else `nvidia-smi` (`gpu_load_posix.cpp`; n/a when neither exists). The logo image is read from the icon the installer puts in `~/.local/share/icons/hicolor/256x256/apps/witty.png` (`ctl/logo_resource_posix.cpp`); without it the text is shown without the image.

**Live bars on Linux:** after printing, `witty --welcome` starts `witty --welcome-live <WITTY_PID>` in its own session (`ctl/live_usage_posix.cpp`). Every pane gets `WITTY_PID` (the terminal's process id) in its environment. The live process cannot read a screen like the Windows one, so it asks the terminal over the remote control socket (`list`, `get-text`), finds three rows that start with CPU, RAM and GPU at the bar column in some pane, and rewrites them through its stdout (the pane's pty) with the same save/move/write/restore text as on Windows. It ends when the bars are gone (scrolled away, cleared, shell ended) or the socket answers no more (window closed). With two welcome tabs open, the first pane that shows the bars gets the updates.
