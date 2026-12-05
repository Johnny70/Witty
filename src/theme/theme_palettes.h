// MODULE: theme/theme_palettes
// RESPONSIBILITY: The named color palettes behind the built-in themes, in two groups.
// DEPENDS ON: theme/theme.h
// EXPOSES: NamedTheme, classic_themes, showcase_themes
#pragma once

#include <vector>

#include "theme/theme.h"

namespace witty {

struct NamedTheme {
    const char* name;
    Theme theme;
};

// campbell (the default), dracula, solarized-dark, gruvbox-dark: cursor and selection colors unset.
const std::vector<NamedTheme>& classic_themes();

// Themes that set every color Witty knows: text, background, 16 ANSI colors, cursor and selection.
const std::vector<NamedTheme>& showcase_themes();

}  // namespace witty
