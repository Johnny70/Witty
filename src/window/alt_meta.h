// MODULE: window/alt_meta
// RESPONSIBILITY: Turn Alt+character into the Meta form shells expect (ESC followed by the character).
// DEPENDS ON: text/text_encoding.h
// EXPOSES: encode_alt_character, is_alt_gr
#pragma once

#include <string>

namespace witty {

// `character` is the UTF-16 unit of WM_SYSCHAR. Printable characters (above the space, not DEL)
// give ESC + the UTF-8 character. Space, control characters and surrogate halves give "" so the
// window keeps their normal Windows meaning (Alt+Space opens the window menu).
std::string encode_alt_character(wchar_t character);

// Windows reports AltGr as Ctrl and Alt held together. Such a press makes text and must not count
// as Ctrl or as Alt for shortcuts and escape sequences.
bool is_alt_gr(bool ctrl_down, bool alt_down);

}  // namespace witty
