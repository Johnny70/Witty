# src/settings_ui

**Responsibility:** The settings window (`witty.exe --settings`, Ctrl+Shift+S in a terminal window): search, categories, a list of every setting with its value and state, and an editor that saves changes into witty.conf.

**Contents:** `settings_window.*` (window class, messages, message loop, `run_settings_window`), `settings_state.h` (the controls and what the window remembers), `settings_list.*` (search box, category list, settings list), `settings_editor.*` (checkbox, drop-down, text box, color swatch and Reset for the selected setting; saving), `settings_layout.*` (control positions, system font, dpi), `theme_gallery.*` (the Theme category: one card per theme, a click saves it, button for the themes folder), `theme_card.*` (paints one card: a small terminal in the theme's colors with its name, sample text, selection, cursor and the 16 colors).

**Behavior:** Every change is validated against the setting table (`config/setting_schema.h`), written to witty.conf at once (other lines and comments stay) and picked up by running Witty windows through their normal file check. Text boxes save on Enter or when they lose focus, Escape puts the saved value back. An empty text for the font or an optional color resets it. Reset removes the line so the built-in value is used. The window checks every 500 ms whether witty.conf was changed by someone else and shows the new values. If witty.conf cannot be read the window opens read-only with an explanation.

**Themes:** the Theme category shows the gallery instead of the list. The card of the theme in use has a frame and "In use". A click writes `theme <name>` to witty.conf at once. The themes folder is read again when the category opens and when the window is activated. Single color lines in witty.conf still change a picked theme; the message says so.

**Not here:** `map` shortcut lines (they have no single value; they stay in the file for now).

**Allowed dependencies:** Win32 (user32, gdi32, comctl32, comdlg32), standard library, `config`, `theme`, `text`, `log`, `window/app_icon.h`.

**Linux (phase 5):** there is no settings window yet. `config_opener.h` / `config_opener_posix.cpp` (`witty --settings`) create witty.conf when missing and open it with `xdg-open`; running windows pick the change up through the normal file check.
