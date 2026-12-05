// MODULE: theme/builtin_themes
// RESPONSIBILITY: The ready-made color themes that `theme <name>` in witty.conf can pick.
// DEPENDS ON: theme/theme.h
// EXPOSES: builtin_theme, builtin_theme_names
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "theme/theme.h"

namespace witty {

// "campbell" (the default), "dracula", "solarized-dark", "gruvbox-dark", "tokyo-night", "catppuccin-mocha",
// "nord", "rose-pine", "one-dark", "witty-neon", "witty-sunset", "matrix", "star-wars", "retro-green", "retro-amber", "commodore-64", "vic-20", "zx-spectrum", "altair-8800", "abc-80", "ms-dos", "amiga-workbench", "classic-mac" and "paper-light". Empty when the name
// is unknown. The first four leave the cursor and selection colors unset, the others set them.
std::optional<Theme> builtin_theme(const std::string& name);

std::vector<std::string> builtin_theme_names();

}  // namespace witty
