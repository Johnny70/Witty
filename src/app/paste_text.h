// MODULE: app/paste_text
// RESPONSIBILITY: Make clipboard text safe to send to the shell.
// DEPENDS ON: standard library
// EXPOSES: prepare_paste_text
#pragma once

#include <string>

namespace witty {

// Line ends ("\n", "\r\n") become "\r". Every control character except "\r" and "\t" is
// removed, so pasted text can never inject escape sequences (including the end marker of
// bracketed paste). With `bracketed` the result is wrapped in ESC[200~ ... ESC[201~.
// Empty input gives an empty result (no markers).
std::string prepare_paste_text(const std::string& text, bool bracketed);

}  // namespace witty
