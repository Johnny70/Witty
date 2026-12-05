// MODULE: theme/classic_themes
// RESPONSIBILITY: The four classic palettes (campbell, dracula, solarized-dark, gruvbox-dark).
// DEPENDS ON: theme/theme_palettes.h
// EXPOSES: see theme_palettes.h
#include "theme/theme_palettes.h"

namespace witty {

const std::vector<NamedTheme>& classic_themes() {
    static const std::vector<NamedTheme> themes = {
        {"campbell", default_theme()},
        {"dracula",
         {{248, 248, 242},
          {40, 42, 54},
          {{{33, 34, 44},    {255, 85, 85},   {80, 250, 123},  {241, 250, 140},
            {189, 147, 249}, {255, 121, 198}, {139, 233, 253}, {248, 248, 242},
            {98, 114, 164},  {255, 110, 110}, {105, 255, 148}, {255, 255, 165},
            {214, 172, 255}, {255, 146, 223}, {164, 255, 255}, {255, 255, 255}}},
          std::nullopt, std::nullopt, std::nullopt}},
        {"solarized-dark",
         {{131, 148, 150},
          {0, 43, 54},
          {{{7, 54, 66},     {220, 50, 47},   {133, 153, 0},   {181, 137, 0},
            {38, 139, 210},  {211, 54, 130},  {42, 161, 152},  {238, 232, 213},
            {0, 43, 54},     {203, 75, 22},   {88, 110, 117},  {101, 123, 131},
            {131, 148, 150}, {108, 113, 196}, {147, 161, 161}, {253, 246, 227}}},
          std::nullopt, std::nullopt, std::nullopt}},
        {"gruvbox-dark",
         {{235, 219, 178},
          {40, 40, 40},
          {{{40, 40, 40},    {204, 36, 29},   {152, 151, 26},  {215, 153, 33},
            {69, 133, 136},  {177, 98, 134},  {104, 157, 106}, {168, 153, 132},
            {146, 131, 116}, {251, 73, 52},   {184, 187, 38},  {250, 189, 47},
            {131, 165, 152}, {211, 134, 155}, {142, 192, 124}, {235, 219, 178}}},
          std::nullopt, std::nullopt, std::nullopt}},
    };
    return themes;
}

}  // namespace witty
