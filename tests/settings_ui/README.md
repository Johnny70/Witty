# tests/settings_ui

**Responsibility:** Tests for `src/settings_ui`.

**Contents:** `theme_card_test.cpp` (color mixing of the cards), `settings_window_test.cpp` (incl. the theme gallery; hidden window and a temporary witty.conf in the temp folder; never the real user config, never shown on screen).

`settings_panel_test.cpp` (Linux: the painted window without a window system: clicks, keys, saving into a temporary witty.conf).

**Allowed dependencies:** `settings_ui`, `config`, `check.h`.
