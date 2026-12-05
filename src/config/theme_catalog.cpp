// MODULE: config/theme_catalog
// RESPONSIBILITY: Implementation of the theme catalog.
// DEPENDS ON: config/theme_catalog.h
// EXPOSES: see theme_catalog.h
#include "config/theme_catalog.h"

#include "theme/builtin_themes.h"

namespace witty {

std::vector<CatalogTheme> build_theme_catalog(const std::vector<CustomTheme>& custom_themes) {
    std::vector<CatalogTheme> catalog;
    for (const std::string& name : builtin_theme_names()) {
        catalog.push_back({name, builtin_theme(name).value(), false});
    }
    for (const CustomTheme& custom : custom_themes) {
        catalog.push_back({custom.name, custom.theme, true});
    }
    return catalog;
}

std::optional<Theme> find_catalog_theme(const std::vector<CatalogTheme>& catalog, const std::string& name) {
    for (const CatalogTheme& entry : catalog) {
        if (entry.name == name) {
            return entry.theme;
        }
    }
    return std::nullopt;
}

}  // namespace witty
