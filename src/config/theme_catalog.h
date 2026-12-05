// MODULE: config/theme_catalog
// RESPONSIBILITY: The list of every theme a user can pick: the built-in ones first, then the user's own, and lookup by name.
// DEPENDS ON: config/custom_themes.h, theme/builtin_themes.h
// EXPOSES: CatalogTheme, build_theme_catalog, find_catalog_theme
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "config/custom_themes.h"
#include "theme/theme.h"

namespace witty {

struct CatalogTheme {
    std::string name;
    Theme theme;
    bool is_custom = false;  // true: read from a file in the themes folder
};

// Built-in themes in their fixed order, then `custom_themes` in the order given. Same input, same list.
std::vector<CatalogTheme> build_theme_catalog(const std::vector<CustomTheme>& custom_themes);

// The theme called exactly `name`, or nothing.
std::optional<Theme> find_catalog_theme(const std::vector<CatalogTheme>& catalog, const std::string& name);

}  // namespace witty
