// MODULE: theme/builtin_themes
// RESPONSIBILITY: Look up the built-in themes by name, classic ones first.
// DEPENDS ON: theme/builtin_themes.h, theme/theme_palettes.h
// EXPOSES: see builtin_themes.h
#include "theme/builtin_themes.h"

#include "theme/theme_palettes.h"

namespace witty {

std::optional<Theme> builtin_theme(const std::string& name) {
    for (const std::vector<NamedTheme>* group : {&classic_themes(), &showcase_themes()}) {
        for (const NamedTheme& entry : *group) {
            if (name == entry.name) {
                return entry.theme;
            }
        }
    }
    return std::nullopt;
}

std::vector<std::string> builtin_theme_names() {
    std::vector<std::string> names;
    for (const std::vector<NamedTheme>* group : {&classic_themes(), &showcase_themes()}) {
        for (const NamedTheme& entry : *group) {
            names.push_back(entry.name);
        }
    }
    return names;
}

}  // namespace witty
