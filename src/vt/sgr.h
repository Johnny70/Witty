// MODULE: vt/sgr
// RESPONSIBILITY: Apply SGR (Select Graphic Rendition) parameters to a Style.
// DEPENDS ON: vt/cell.h, theme/theme.h
// EXPOSES: apply_sgr
#pragma once

#include <vector>

#include "theme/theme.h"
#include "vt/cell.h"

namespace witty {

// Empty `params` means reset. -1 (omitted) counts as 0.
// Supports reset, bold (1), dim (2), italic (3), underline (4, 21), blink (5, 6), inverse (7),
// hidden (8), strikethrough (9) and their off codes, 16 colors, 256 colors and truecolor for
// 38/48/58 (underline color), and 59.
// `after_colon[i]` is true when params[i] was separated from params[i-1] by ':' instead of ';'
// (a missing entry means false). Colon groups are 4:n (underline style 0-5), 38/48/58:5:n and
// 38/48/58:2:[colorspace:]r:g:b; any other colon group is skipped. A malformed `;` extended
// color stops processing of the remaining parameters.
// Color codes 30-37, 40-47, 90-97, 100-107 and palette indexes 0-15 use `ansi`.
void apply_sgr(Style& style, const std::vector<int>& params,
               const std::vector<bool>& after_colon = {}, const AnsiColors& ansi = kCampbellAnsi);

}  // namespace witty
