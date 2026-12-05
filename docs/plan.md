# Witty: plan to a usable "Kitty for Windows"

Status 2026-10-19: phases 1-5 done (VT core, ConPTY, D3D/DirectWrite renderer, tabs and splits, scrollback, selection, clipboard, Kitty graphics via OSC 7777, remote control through a pipe). 49/49 tests.
This plan is based on reading `src/`, not on running every feature. Each phase below ends with the CLAUDE.md rules satisfied: files at most ~200 lines, README per directory, tests, devlog entry, live check on the secondary monitor only.

## Why it is not usable as a daily terminal yet

The biggest gaps are in the emulation, not in the Kitty extras:

1. No alternate screen (`?1049`): vim, less, htop, man and git's pager break the scrollback.
2. No application cursor keys (`?1`), so arrow keys are wrong in vim/readline apps that request them.
3. No mouse reporting, no focus events, no OSC window titles, no cursor shape.
4. Style has only bold, underline and inverse (no italic, dim, strikethrough, blink, hidden, underline styles or colors).
5. No wide (CJK, emoji) or combining characters.
6. Resize cuts the grid (no reflow) and copied text does not rejoin wrapped lines.
7. No config for colors, key bindings or shell; fixed 96 dpi.

## Phase 6: terminal correctness (must have)

| # | Item | Notes |
|---|---|---|
| 6.1 | Alternate screen `?47/1047/1048/1049` | DONE 2026-10-19: second grid in `Screen`, no scrollback while active, own images, 9 tests |
| 6.2 | DONE 2026-10-19 (focus is reported for window focus only, not when switching panes): `?1` app cursor, `?7` autowrap, `?6` origin, `?12` blink, `?1004` focus, `?2026` synchronized output | Keys in `window/key_translator` depend on `?1` |
| 6.3 | DONE 2026-10-19 (ECH and DECSTBM edge cases were not reviewed separately; `ESC =`/`ESC >` only store the flag, numpad keys are not translated): Remaining CSI/ESC: tab stops (HTS, TBC, CHT, CBT), `REP`, `ECH` checks, `DECSTBM` edge cases, `ESC =`/`ESC >`, `ESC c` reset, `DECSCUSR` cursor shape, DA2, XTVERSION, DSR variants | Each with a test |
| 6.4 | DONE 2026-10-19 (blink is stored but not animated; overline 53 is ignored): Full SGR: italic, dim, strikethrough, blink, hidden, double/curly/dotted underline, underline color (58/59), 38/48 with `:` | Extends `Style`, renderer draws them |
| 6.5 | DONE 2026-10-19 (OSC 1 is ignored; OSC 7 is stored but not used yet; OSC 52 is write only with no config switch; links are marked with a dotted underline and opened with Ctrl+click, there is no hover; checked live on 2026-10-20: title, link marking and clipboard work, Ctrl+click and bell flash only by unit tests): OSC 0/1/2 titles, OSC 7 cwd, OSC 8 hyperlinks, OSC 52 clipboard (write only by default), OSC 10/11/12 color queries, bell | Tab labels use titles |
| 6.6 | DONE 2026-10-20 (the wheel is only reported, not turned into arrow keys on the alternate screen; ?1005/?1015 and ?1007 are not supported; wheel and hover go to the focused pane; checked live with press, release, right button and wheel in SGR form): Mouse reporting `?1000/1002/1003/1006` | Shift bypasses it for selection |
| 6.7 | DONE 2026-10-20 (fixed width table, not Unicode data files; at most two combining marks per cell; emoji sequences with ZWJ or skin tone become separate characters on one cell and are not merged into one wide glyph; a variation selector does not widen the character before it; checked live: CJK, hangul, emoji and combining marks line up): Wide and combining characters (width table, two-cell glyphs, grapheme clusters) | Touches parser, screen, renderer, selection |
| 6.8 | DONE 2026-10-20 (primary screen only: the alternate screen, screens with images and a width below 2 are cropped; a space at a wrap point before a wide character is lost when rejoining; after a reflow the view jumps to the bottom and the selection is cleared; checked live: a long line rewraps when the window narrows and widens): Resize with reflow, soft-wrap flag per row, selection copy rejoins wrapped lines | |

Exit test: vim, less, htop, nano, tmux, git log, fzf, a CJK/emoji file all behave as in Windows Terminal.

## Phase 7: Kitty protocols

| # | Item |
|---|---|
| 7.1 | DONE 2026-10-20 (not tested live; flags 1, 2, 8 and 16 are acted on, flag 4 is accepted but alternate keys are never sent; modifier-only keys and keys without a character such as dead keys and the numpad are not reported; text keys are identified by the unshifted character of the active layout; no shifted-key field): Kitty keyboard protocol (`CSI > u`, progressive enhancement flags) |
| 7.2 | DONE 2026-10-20 (not tested live; PARTIAL by design: file and temp-file transmission `t=f`/`t=t` only inside the temp directory or the user profile (temp-file deletion only in temp, name must contain `tty-graphics-protocol`), no shared memory `t=s`, no file offset/size keys, no animation, no unicode placeholders, no relative placement; delete targets `p/P`, `x/X`, `y/Y` added): Graphics extras |
| 7.3 | DONE 2026-10-20 (not tested live; reduced form: the text is printed at normal size and padded with spaces to `w` cells or `s` times its width, so layout matches but nothing is drawn larger; only keys `s` and `w` are read, no fractional scaling, no vertical/horizontal alignment; underline/cursor extras not done): Text sizing protocol (OSC 66) |
| 7.4 | DONE 2026-10-20 (not tested live; `launch` takes no cwd, env or title, only where=tab/right/down and text typed into the new shell; `ls` gives titles, sizes and the split tree but no cwd or running command; resize-pane is in percent of the split; get-text scrollback joins only rows that autowrapped, ConPTY repaints end rows without that mark): Remote control to match `kitten @`: set-title, focus-pane, close-tab, resize-pane, launch, get-text with scrollback and extent, ls with JSON tree, send-key |
| 7.5 | DONE 2026-10-20 (not tested live; PNG files only, up to 32 MiB; width is the pixel width / 8 columns capped to the console width, cells assumed twice as high as wide): `wittyctl icat <file.png>` using the OSC 7777 path |

## Phase 8: windows, tabs and layout

| # | Item |
|---|---|
| 8.1 | DONE 2026-10-20 (not tested live; no rotate panes; no stack/other layouts, those are 8.3; no resize cursor over a gap; zoom follows focus when changing pane): Drag to resize splits, keyboard resize, zoom pane (stack layout), swap and rotate panes |
| 8.2 | DONE 2026-10-20 (not tested live; rename is typed in the tab itself with Enter/Esc, no cursor movement inside the name; moving a pane to an existing tab is not done, only to a new tab; a new window is a new process, so it does not share tabs; no remote commands for these, that is 7.4): Tabs: rename, reorder by drag, close buttons, move pane to tab, new OS window |
| 8.3 | DONE 2026-10-20 (not tested live; Ctrl+Shift+L cycles tall, fat, grid, horizontal, vertical, every pane gets an equal share and keeps its order; stack is the existing zoom; no per-layout options such as bias or mirroring, no remote command, no config for a start layout): Layouts like Kitty |
| 8.4 | DONE 2026-10-20 (not tested live; off by default, `restore_session true` in witty.conf; saved only when the window closes normally, not after a crash; window size and position, scrollback and running programs are not saved; a pane's folder is only known when its shell reports it with OSC 7, cmd.exe does not, so such panes restart in the default folder; a second window shares the file and the last one to close wins; `wittyctl launch` gained `cwd=` with %20 for spaces): Session files (restore tabs, splits, cwd), `wittyctl launch` |
| 8.5 | DONE 2026-10-20 except scrollback in a pager (not done; not tested live; a search match must lie inside one row; jump to prompt works only when the shell sends OSC 133;A, nothing sets that up yet; a reflow forgets earlier prompts; dragging after a double or triple click does not extend the selection): Scrollback search (Ctrl+Shift+F), scrollback in pager, jump to prompt (shell integration marks), select by word/line/rectangle, URL detection and Ctrl+click |

## Phase 9: look, config and Windows integration

| # | Item |
|---|---|
| 9.1 | DONE 2026-10-20 (font size and start size scale with dpi; the pane gap and tab bar padding stay fixed pixels; both monitors here are 96 dpi so a dpi change was only covered by unit tests of the scaling, startup was checked live) Per-monitor DPI (`WM_DPICHANGED`, remove `SetProcessDPIAware`) |
| 9.2 | DONE 2026-10-20 for colors, cursor, padding and key bindings (witty.conf keys `foreground`, `background`, `color0`-`color15`, `cursor_color`, `selection_background`, `selection_foreground`, `cursor_shape` block|underline|beam, `cursor_blink`, `padding` 0-100 px, and `map ctrl+shift+y new_tab` lines that win over the built-in shortcuts, `none` switches one off; unit tested only, only the colors of the first step were looked at live; cells already written keep their old colors when the theme is set; NOT done and not planned for now: opacity, tab bar style, font fallback, ligatures/font features; bold/italic fonts already worked; a faulty `map` or other line is logged and skipped; the config is read once at start, live reload is 9.3): Config: 16 theme colors, foreground/background/cursor/selection, opacity, padding, cursor style and blink, tab bar style, shell (still only from whitelisted paths), key bindings (`map` lines), font variants (bold/italic), font features and ligatures, fallback fonts |
| 9.3 | DONE 2026-10-20 (`theme <name>` with campbell, dracula, solarized-dark, gruvbox-dark; saving witty.conf is noticed within 100 ms by last-write time and size and applies colors, cursor, padding and `map` lines; font, scrollback, window size and restore_session need a restart; cells already drawn with an ANSI color keep it; a program's cursor style is reset to the config one; unit tested only, not seen live): Live config reload, a few built-in themes |
| 9.4 | DONE 2026-10-20 (Alt+x gave ESC x live (PowerShell read it as Alt+X, 2026-10-21); not tried: real IME, an AltGr keyboard, the multi-line paste dialog (tried 2026-10-22: Ctrl+Shift+V pastes a single line live, but PowerShell keeps bracketed paste on so no dialog is expected there, and a program without bracketed paste could not be driven because Windows refused to bring the test window to the front;); config keys `alt_sends_escape` (default true, Alt+key sends ESC + key; AltGr is text) and `confirm_multiline_paste` (default true, asks before pasting several lines unless the program turned bracketed paste on); both reload live; Alt adds to the modifier of cursor/function keys): Unicode input (IME), AltGr, dead keys, Alt-as-Meta option, paste confirmation for multi-line, bracketed paste checks |
| 9.5 | PARTLY DONE 2026-10-20 (the screen grid is a row ring buffer, so a scroll moves no cells; `witty_bench` in Release gives about 15.8 MB/s on 100 MB, was 3.1 MB/s; NOT done: dirty-row rendering, idle CPU and startup time were not measured; startup seen live 2026-10-21 with the Release build: window visible after 0.6 s, idle CPU 0.3% of one core, 49 MB; dirty-row rendering still not done): Performance: dirty-row rendering, large output throughput (`cat` of 100 MB), idle CPU, startup time |
| 9.6 | PARTLY DONE 2026-10-20 (`packaging/` has a portable zip script and per-user install/uninstall scripts with a Start menu entry, HKCU only; `witty.exe --cwd <folder>` opens in a folder and skips session restore; run live 2026-10-21 (zip built from Release, install with -OpenHereMenu made the shortcut and both folder menu entries, the installed witty.exe opened in a folder with a space via --cwd, uninstall removed all of it); NOT done: MSI/MSIX installer, default-terminal registration, code signing): Packaging: installer or portable zip, Start menu entry, `wt`-style default profile, optional "open Witty here" |

## Phase 10: hardening

- DONE 2026-10-20 (deterministic seeded tests `vt/fuzz_parser_test`, `vt/graphics/fuzz_graphics_test`; unit tested only): Fuzz the parser and graphics decoder (inflate, PNG, base64), limits on memory per image and total.
- Several windows at once seen live 2026-10-21 (two windows run side by side, `wittyctl` asks for `--pid`; `--cwd C:\Windows` opened the shell there). Refusal of another Windows user on the pipe NOT checked (needs a second account). The two unchecked items from phase 5: another Windows user is refused on the pipe; several windows at once.
- Crash logging DONE 2026-10-20 (`log/crash_handler`, unhandled exception code and address are logged; not provoked live). Seen live 2026-10-21 (Debug, secondary screen): the window was resized 40 times while PowerShell printed thousands of lines and stayed alive; `exit 7` closes the window. NOT done: logging of the shell exit code.
- Crash logging (original text), device-loss recovery under load, ConPTY edge cases (resize while output floods, shell exit codes).

## Suggested order and rough size

| Phase | Size | Why this order |
|---|---|---|
| 6 | large, 2-3 weeks of sessions | Without it nothing else is worth using |
| 9.1, 9.2 (colors, bindings) | medium | Daily comfort |
| 8.1-8.2, 8.5 | medium | Kitty's identity: splits, search, URLs |
| 7.1, 7.4 | medium | Makes modern TUI apps and scripting work |
| 7.2, 7.3, 8.3, 8.4, 9.3-9.6, 10 | medium each | Polish and completeness |

## Rules for every item

Tests first for pure code (`vt`, `layout`, `config`, `remote`); live checks only on the secondary monitor and never in the user's terminal panel; one devlog entry per session; no file over ~200 lines, so new work goes in new modules with their own README.
