# src/theme

**Responsibility:** The colors of a terminal (default text, background, 16 ANSI colors) and parsing of `#rrggbb`.

**Contents:** `theme.h` (`Rgb`, `Theme` with `effect` and the 8-bit style `border` + `border_share`: a colored frame around the screen, share of the shorter side, never less than the `padding` setting, the default Campbell colors), `hex_color.*`, `builtin_themes.*` (lookup by name), `theme_palettes.h` with `classic_themes.cpp` (campbell, dracula, solarized-dark, gruvbox-dark; cursor and selection unset) and `showcase_themes.cpp` (tokyo-night, catppuccin-mocha, nord, rose-pine, one-dark, witty-neon, witty-sunset, matrix, star-wars (tilts the window like the opening crawl) and retro-green / retro-amber (old CRT look: glow, scanlines, flicker); the look is Theme::effect, effect_strength and border, set by builtin themes and changeable with the look keys of witty.conf and theme files; paper-light; they set text, background, 16 ANSI colors, cursor and selection), `tab_bar_colors.*` (the tab bar colors, mixed from the theme so the bar fits dark and light themes).

**Allowed dependencies:** Standard library only. `vt`, `render`, `config` and `app` may depend on `theme`.
