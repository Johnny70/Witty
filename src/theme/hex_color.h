// MODULE: theme/hex_color
// RESPONSIBILITY: Parse a color written as #rrggbb and write one back.
// DEPENDS ON: theme/theme.h
// EXPOSES: parse_hex_color, format_hex_color
#pragma once

#include <string>

#include "theme/theme.h"

namespace witty {

// Accepts exactly '#' followed by six hex digits (either case). Returns false and leaves `color`
// unchanged for anything else.
bool parse_hex_color(const std::string& text, Rgb& color);

// '#' and six lowercase hex digits, the form parse_hex_color reads.
std::string format_hex_color(const Rgb& color);

}  // namespace witty
