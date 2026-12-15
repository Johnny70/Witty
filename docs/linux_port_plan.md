# Linux port plan

Goal: Witty runs on Linux with the same terminal, tabs, themes and screen effects (crawl, retro/CRT, rain).
Windows stays the reference; every phase ends with Windows still green.

## Where the Windows code sits (inventory)

- Portable core, no change: `vt/` (parser, screen, graphics), `layout/`, `theme/`, `find/`, `session/` logic, `app/` logic
  (workspace, interaction, command line), `window/` key logic (kitty encoder, key bindings, alt/meta).
- Small Windows leaks inside otherwise portable modules (wide strings, file and time calls, `windows.h`):
  `config/` (loader, saver, watcher), `text/text_encoding`, `log/` (log, crash handler), `welcome/` (system stats, gpu load),
  `app/` (session_store, start_directory, link_opener, graphics_file_reader, new_window, remote_keys, application_update).
- Must be replaced per platform:
  - `render/` (D3D11, Direct2D, DirectWrite, WIC PNG): ~2.9k lines.
  - `window/` Win32 window, class, context menu, icon, DPI: ~1k lines.
  - `pty/` ConPTY and shell locator.
  - `clipboard/`, `remote/` (named pipes + pipe security), `ctl/` (console, usage locator, logo resource).
  - `settings_ui/` (Win32 controls), `update/` (WinHTTP, BCrypt SHA-256, exe swap).
  - Build: `CMakeLists.txt` links user32, d3d11, d2d1 and others; `.rc` resources; `WIN32` executable.

## Decisions

Decided: OpenGL only on Linux (no Vulkan, no native X11/Wayland code). Testing happens on the user's Linux machines,
not on this Windows machine. Still open: 2 to 4 below.

1. Renderer (decided, OpenGL): **SDL3 window + OpenGL 3.3 core, FreeType + HarfBuzz** (recommended: one renderer, later reused on macOS via
   SDL3's Metal-backed GPU API or ANGLE) versus native X11/Wayland + Vulkan. Recommendation: SDL3 + OpenGL first.
2. Display servers: X11 and Wayland both through SDL3 (no own protocol code).
3. Distribution: AppImage plus a tarball first; distro packages later.
4. Minimum test setup: one X11 machine, one Wayland machine, one HiDPI screen.

## Phases

### Phase 0: platform seams (on Windows, no behaviour change) ~1 week
- Done 2026-11-29: Pty interface (`pty/pty.h`, `create_pty`), clipboard without `windows.h` (`NativeWindowHandle`).
- Done 2026-11-29: RemoteServer interface (server side of ipc), `paths/app_data_folder`.
- Done 2026-11-29: `paths/user_folders` (own executable, temp, home).
- Done 2026-11-29: ipc client side (`remote/remote_client.h`).
- Done 2026-11-29: file paths cross the seams as `std::filesystem::path` (config, session, welcome, paths); chosen over UTF-8 `std::string` because `path(std::string)` is ANSI on Windows.
- Done 2026-11-29: `Renderer` interface + `create_renderer` (`render/renderer.h`), scene data in `render/scene_view.h` (no Direct2D).
- Done 2026-11-29: `Window` interface + `create_window` (`window/window.h`); the Win32 class is `Win32Window`. Dialogs, foreground check, taskbar flash and the context menu are behind it.
- Done 2026-11-29: `Application` has no Win32 calls left (`clock/monotonic_clock`, Window input state and process helpers, `own_process_id`).
- Phase 0 status: the seams are in. `grep windows.h src` still lists portable-looking modules that need a platform split in phase 1: `config/` (loader, saver, watcher), `app/` (session_store, link_opener, remote_keys, start_directory, new_window, graphics_file_reader, application_update, welcome_command), `log/`, `text/text_encoding`, `clipboard/`, `welcome/` (policy, stats, gpu), `window/` key code files (VK codes in key_translator, command_translator, key_binding, kitty_key_map), `update/`, `ctl/`, `settings_ui/` headers.
- Interfaces, one file each: `platform/window_host.h`, `platform/pty.h`, `platform/clipboard.h`, `platform/ipc_channel.h`,
  `platform/renderer.h`, `platform/paths.h` (config dir, session dir, shell), `platform/text_io.h` (UTF-8 paths).
- `app/` talks only to these. Windows implementations move behind them (`platform/windows/`).
- Switch internal paths and strings to UTF-8 `std::string` at the seam; convert only inside the Windows layer.
- Exit: all current tests pass; `grep windows.h` finds hits only under `platform/windows/` and `render/d3d*`.

### Phase 1: portable core builds and tests on Linux ~3 days
- CMake: platform switch; `witty_core` compiles with gcc/clang on Linux; tests run (vt, layout, config, theme, session).
- Add CI job (GitHub Actions, ubuntu) running ctest.
- Exit: core tests green on Linux, no window yet.
- **Status: done.** CI is `.github/workflows/linux-core.yml`. Linux runs 104 tests; the rest need Windows until phases 2-4 (pty, ipc, clipboard, render, window) replace their Win32 parts.

### Phase 2: pty, ipc, clipboard, paths ~1 week
- `forkpty` + `SIGWINCH`/`TIOCSWINSZ`, `$SHELL` fallback to `/bin/sh`, child cleanup, non-blocking reader (poll).
- Unix socket in `$XDG_RUNTIME_DIR` with 0600 permissions (replaces named pipe + security descriptor).
- Clipboard through SDL3 (X11 and Wayland); config in `$XDG_CONFIG_HOME/witty`, session in `$XDG_STATE_HOME/witty`.
- `wittyctl` over the socket.
- Exit: headless test runs a shell through the pty, sends keys, reads screen text via `wittyctl`.
- **Status: done.** Exit test is `tests/app/headless_shell_test` (shell, keys and screen text over the Unix socket; wittyctl uses the same client code). Linux runs 114 tests. The clipboard is in-memory until the SDL window (phase 3) brings X11/Wayland access.

### Phase 3: window and plain renderer ~2 weeks
Status: done (2026-11-29): a Linux `witty` binary starts, opens a tab and is driven through `wittyctl` (checked headless with SDL's dummy driver). Not yet seen on a real X11/Wayland screen. Deviation: SDL2 instead of SDL3. The first renderer was a CPU renderer shown through the window surface; since 2026-12-15 `GlRenderer` (OpenGL 3.3 core, glyph atlas, effects as shaders, see `src/render/README.md`) is used when the window can have OpenGL and the CPU renderer is the fallback. Not done: HarfBuzz shaping, color emoji, ligatures.
- SDL3 window host: keys to the existing key translators, text input and IME, mouse, wheel, DPI scale, focus, resize, tab bar.
- OpenGL renderer: glyph atlas (FreeType + HarfBuzz, fallback fonts, color emoji, ligatures optional), cell grid, cursor,
  selection, underline styles, images (kitty graphics, PNG via stb_image or libpng), tab bar.
- Font discovery through fontconfig (default monospace).
- Exit: usable terminal with the flat look, themes and tabs; compare against Windows with the same theme (screenshot diff by eye).

### Phase 4: screen effects as shaders ~1 week
Status: done. First (2026-11-29) as CPU effects (`software_*_effect`), then (2026-12-15) as shaders in `GlRenderer` (`gl_passes`, `gl_rain`); geometry modules are shared, pixel tests are `software_frame_painter_test` and `gl_renderer_test` (GPU against CPU). Looked at on a real X11 screen with an NVIDIA GPU, not yet on Wayland or Mesa.
- Crawl (matrix + far edge), retro/CRT (scanlines, vignette, motion), rain. (The portal theme was dropped on 2026-11-29.)
- Same constants as now (`crawl_geometry`); geometry tests stay shared, pixel tests become per backend.
- Exit: all special themes look right on X11 and Wayland.

### Phase 5: settings UI, updates, packaging ~1.5 weeks
Status: DONE except the exit test. Settings on Linux = `witty --settings` opens a painted settings window like the Windows one (src/settings_ui, SDL + CPU canvas); its "Open witty.conf" button opens the file in the editor. Updater: libcurl + ELF swap + `version-linux.json`. Packaging: tarball + `install.sh` + desktop file + icon via `tools/make_release_linux.sh` (no AppImage). Install/update/uninstall run in WSL Ubuntu only, not on two distros; the update download was not tried against a live server.
- Settings UI: first version as a section inside the terminal window (or SDL-drawn panel) instead of Win32 controls.
- Updater: HTTPS via libcurl, SHA-256 via a small portable implementation, swap by replacing the AppImage or tarball folder.
- AppImage build script in `tools/`, desktop file, icon, `make_release` equivalent for Linux, version.json for both platforms.
- Exit: install, update and uninstall tested on two distros.

### Phase 6: hardening ~1 week
Status: PARTLY DONE. Done: Linux crash handler (signals, tested in a child process), `witty_bench` on Linux, CPU measurement. Measured in WSL on the SDL dummy driver, Release, 8 s idle: none 1.8%, crt 2.9%, crawl 2.8%, retro 32%, after a sliding-window blur and cheaper vignette math 25% (retro repaints every 100 ms on the CPU; the rest is mostly the per-pixel pass and presenting). witty_bench: 27.5 MB/s (200 MB, not compared with Windows). Not done (needs real X11/Wayland screens): decorations, clipboard, key repeat, fractional scaling, multi-monitor.
- Wayland quirks (decorations, clipboard, key repeat), fractional scaling, multi-monitor, crash handler (signal handler, log).
- Performance run with `witty_bench`, idle CPU check with effects on and off.

Total: about 7 to 9 weeks of focused work for one developer; less with Claude doing most of the code, since phases
0 to 2 are mechanical.

## Risks

- Cannot be verified headless on this Windows machine: phases 3 to 6 need the user's Linux machines for looking at it.
- Text quality (shaping, emoji, wide characters) is the largest unknown and decides the schedule of phase 3.
- Settings UI redesign is a UX task under the project's UX-first rule, not a port.
- Every new directory needs a README and a test mirror; the platform layer adds many small files.

## Order of work and first step

Start with phase 0 on Windows: interfaces for pty, clipboard, ipc and paths first (smallest, most mechanical), renderer
and window interfaces last. Each interface is one change with tests green before the next.
