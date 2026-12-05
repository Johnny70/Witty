// MODULE: vt/char_width
// RESPONSIBILITY: How many terminal cells a character occupies: 0 (combining), 1 or 2 (wide).
// DEPENDS ON: standard library
// EXPOSES: char_width
#pragma once

namespace witty {

// 0 for combining marks, variation selectors and zero width joiners/spaces, 2 for East Asian
// wide and fullwidth characters and emoji, 1 for everything else. A fixed table, not the font.
int char_width(char32_t codepoint);

}  // namespace witty
