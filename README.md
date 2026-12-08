# Witty

A terminal emulator in C++20 for Windows and Linux, modelled on Kitty (https://sw.kovidgoyal.net/kitty/). The Linux port (SDL2 window, CPU renderer) is described in `docs/linux_port_plan.md`.

## Status: phase 5

Everything from phase 4 plus remote control through a named pipe (`wittyctl`, see below). Phase 4 was the Kitty graphics protocol (RGB/RGBA/PNG, zlib, chunking, put/delete/query, z-index, crop and cell sizing).

**Important:** Windows' ConPTY removes APC strings (`ESC _ G ...`), so standard Kitty clients cannot reach the terminal that way. Witty therefore also accepts the same command as `ESC ] 7777 ; <control data> ; <base64> BEL`. In that form the cursor is not moved (ConPTY owns it): print the newlines yourself, and flush text and wait ~100 ms before an image, because ConPTY forwards OSC immediately but batches text. Limits: no animation, no unicode placeholders.

| Keys | Action |
|---|---|
| Ctrl+Shift+T | New tab |
| Ctrl+Tab / Ctrl+Shift+Tab | Next / previous tab (clicking a tab also works) |
| Ctrl+Shift+D / Ctrl+Shift+E | Split right / split down |
| Ctrl+Shift+L | Cycle the layout of the tab: tall, fat, grid, horizontal, vertical |
| Ctrl+Shift+] / Ctrl+Shift+[ | Next / previous pane (clicking a pane also works) |
| Ctrl+Shift+Arrows | Make the pane wider / narrower / taller / shorter (dragging the gap between panes also works) |
| Ctrl+Shift+Z | Zoom the pane to the whole window and back |
| Ctrl+Shift+, / Ctrl+Shift+. | Swap the pane with the previous / next one |
| Ctrl+Shift+F1 | Open the welcome screen in a new tab (logo, features, system usage) |
| Ctrl+Shift+F2 | Rename the tab (type, Enter to keep, Esc to cancel; empty name = automatic) |
| Ctrl+Shift+M | Move the pane into its own tab |
| Ctrl+Shift+N | New window |
| Tab close button (x), dragging a tab | Close the tab / change the tab order |
| Ctrl+Shift+F | Search the scrollback (Enter / Up = older match, Down = newer, Esc = close) |
| Ctrl+Shift+K / Ctrl+Shift+J | Previous / next prompt (the shell must send OSC 133;A) |
| Double click / triple click / Alt+drag | Select a word / a line / a rectangle |
| Ctrl+click | Open a link, also a plain-text http(s) address |
| Ctrl+Shift+W | Close pane (closing the last pane closes the tab, the last tab closes Witty) |
| Ctrl+Shift+C / Ctrl+Shift+V, Shift+Insert | Copy / paste |
| Shift+PageUp / Shift+PageDown, mouse wheel | Scroll the focused pane |

Settings are read from `%APPDATA%\Witty\witty.conf` (see `src/config/README.md`): `font_family`, `font_size`, `scrollback_lines`, `window_width`, `window_height`, `restore_session`, `screensaver_minutes` (Matrix rain after idle time, off by default), `cursor_shape`, `cursor_blink`, `padding`, `update_url` (automatic update check, see `src/update/README.md`), colors (`foreground`, `background`, `cursor_color`, `selection_*`, `color0`-`color15`), the look (`screen_effect` (none, crawl, retro, crt), `effect_strength` (10-200 %, default 100: tilt of crawl, scanlines and dark corners of retro/crt), `border_percent` (0-15 % frame around the terminal) and `border_color`) and `map` key bindings, plus `theme` (the name of one of your own themes, see below, or campbell, dracula, solarized-dark, gruvbox-dark, tokyo-night, catppuccin-mocha, nord, rose-pine, one-dark, witty-neon, witty-sunset, matrix, star-wars, retro-green, retro-amber, commodore-64, vic-20, zx-spectrum, altair-8800, abc-80, ms-dos, amiga-workbench, classic-mac, paper-light). Saving witty.conf applies colors, cursor, padding and key bindings without a restart. **Own themes:** open the settings window (Ctrl+Shift+S), pick Theme and press "Open themes folder". Save a `.conf` file there (the file name is the theme name, e.g. `Midnight.conf`) with color lines like `background #101820`, `foreground #e6d9ff`, `color1 #ff5555`, `cursor_color`, `selection_background`; an optional first line `theme dracula` starts from a built-in theme. The theme then shows as a card with a preview in the gallery.
Limits: tab labels are "Tab N" (no OSC titles), no wide or combining characters, no mouse reporting to applications, no soft-wrap rejoin on copy.

## Remote control

Every Witty window listens on `\.\pipe\witty-<process id>` (only the current user can open it). `wittyctl` talks to it:

```
wittyctl list
wittyctl new-tab
wittyctl split-right
wittyctl send-text text=echo hi
wittyctl get-text pane=1
wittyctl select-tab index=1
wittyctl ls
wittyctl set-title index=1 text=build
wittyctl focus-pane pane=2
wittyctl resize-pane axis=right amount=10
wittyctl launch where=right text=dir
wittyctl send-key keys=ctrl+c
wittyctl get-text extent=all
```

Replies are one line of JSON; exit code 0 means `"ok":true`. With several windows use `wittyctl --pid N ...`. Details in `src/remote/README.md`.

## Build and test

Requires CMake and a C++ toolchain with the Windows SDK (Visual Studio Build Tools).

```
cmake -S . -B build -G "Visual Studio 16 2019" -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
build\Debug\witty.exe
```

Use the generator that matches your installed Visual Studio with the C++ workload.

### Linux

Needs g++, cmake, ninja, pkg-config and the development packages `libsdl2-dev libfreetype-dev libfontconfig-dev libcurl4-openssl-dev`.

```
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux
ctest --test-dir build-linux --output-on-failure
build-linux/witty
```

`tools/make_release_linux.sh` makes the update zip and an install tarball. `witty --settings` opens witty.conf in your editor.

`witty --exec <program> [args...]` runs that command instead of the usual shell in the first tab (closing when it ends, like any other shell exiting) - for a caller that wants to show one real command running visibly without writing its own terminal. `<program>` must be an absolute path (Witty never searches `PATH`, see `src/pty/shell_locator.h`); everything after `--exec` is passed through literally, so it must come last on the command line.

## Layout

| Path | Responsibility |
|---|---|
| `src/` | Application code, one directory per responsibility |
| `tests/` | Tests, mirroring `src/` exactly |
| `docs/` | Documentation and `devlog.json` |
