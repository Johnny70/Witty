# src/vt

**Responsibility:** Terminal emulation: turn a VT/xterm byte stream into a character grid. Platform independent.

**Contents:**
- `cell.h`, `palette.*`: cell, style and 256-color palette
- `screen.h`, `screen.cpp`, `screen_edit.cpp`, `screen_alternate.cpp`: grid, cursor, erase/insert/delete/scroll, alternate screen (modes 47, 1047, 1048, 1049; blank on entry, no scrollback, own images)
- `utf8_decoder.*`: incremental UTF-8 decoding
- `keyboard_flags.*`, `csi_keyboard.*`: the Kitty keyboard protocol flag stack (one for the primary and one for the alternate screen) and its sequences `CSI > f u` push, `CSI < n u` pop, `CSI = f ; m u` set and `CSI ? u` query
- `csi_sequence.h`, `csi_dispatch.*`, `sgr.*`: CSI execution and SGR (bold, dim, italic, blink, hidden, strikethrough, five underline styles via `4:n`, underline color 58/59, 16/256/true colors with `;` and `:`; the parser records which parameters followed a `:` in `CsiSequence::after_colon`); private modes handled: 1 (application cursor keys), 6 (origin), 7 (autowrap), 12 (cursor blink), 25, 47, 1047, 1048, 1049, 1004 (focus reporting), 2004, 2026 (synchronized output); 1000/1002/1003 (mouse tracking level, `MouseTracking`) and 1006 (SGR mouse reports); the plain on/off ones live in `terminal_modes.h`, set in `screen_modes.cpp`
- `tab_stops.*`, `screen_tabs.cpp`: tab stops (HTS, TBC, CHT, CBT, TAB); `screen_reset.cpp`: ESC c full reset (keeps scrollback)
- `csi_reports.*`: terminal replies (DSR 5/6/?6/?15, DA1, DA2, XTVERSION)
- `parser.*`, `parser_escape.cpp`, `control_codes.h`: the state machine (ESC D/E/H/M/7/8/=/>/c; CSI also handles REP and DECSCUSR)
- `osc_handler.*`, `host_events.h`, `hyperlinks.*`, `text_sanitizer.*`, `screen_host.cpp`: OSC 0/2 titles, 7 working directory, 8 hyperlinks (`Cell::hyperlink` id into a bounded `HyperlinkTable`), 10/11/12 color queries, 52 clipboard write (read `?` is ignored), BEL. The screen only records these in `HostEvents` (title, directory, bell count, clipboard text); the host reads and clears them. Titles and clipboard text are re-decoded as UTF-8, stripped of control characters and size capped.
- `char_width.*`, `screen_text.cpp`, `cell_text.*`: character widths (a fixed table: combining marks and joiners 0, East Asian wide and emoji 2, else 1), writing wide characters (two cells: `Cell::wide` and `Cell::continuation`, wrap when one cell is left, the other half is blanked when one half is overwritten or erased) and combining marks (kept in `Cell::combining`, two at most), and the UTF-8 text of a cell for copying
- `palette.*`, `sgr.*` take the 16 ANSI colors from `Screen::theme()` (type in `src/theme`)
- `scrollback.*`: bounded history (10000 lines)
- `screen_prompts.cpp`: prompt start marks from OSC 133;A (`mark_prompt`, `prompt_lines`); they move with the text and are dropped when the line leaves the history or the history is reflowed
- `reflow.*`, `screen_resize.cpp`: resize. `Cell::wrapped` marks a row that continues on the next row; `reflow_lines` joins such rows (history and screen) and cuts them at the new width without splitting wide characters, and tracks the cursor and the top of the screen. Only the primary screen is reflowed; the alternate screen, screens with images and widths below 2 are cropped
- `osc_text_sizing.*`: OSC 66 (text sizing) in a reduced form: prints the text and pads with spaces to the width the scaled text would take
- `graphics/`: Kitty graphics protocol (own README)
- `selection.*`, `selection_text.*`, `utf8_encoder.*`: stream selection and its text

**Allowed dependencies:** Standard library only. No Win32, no `log` (graphics errors are collected and logged by `app/session`).

**Known limits:** selected text does not rejoin soft-wrapped lines, OSC strings other than 0/2/7/8/10/11/12/52/66 and DCS strings are swallowed (graphics are handled, see `graphics/`), unsupported CSI sequences are ignored without logging to avoid log floods.
