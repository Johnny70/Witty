// MODULE: window/key_translator
// RESPONSIBILITY: Translate non-character keys (arrows, F-keys, ...) to terminal byte sequences.
// DEPENDS ON: Win32 VK_ constants (in the .cpp only)
// EXPOSES: translate_virtual_key
#pragma once

#include <string>

namespace witty {

// Returns the escape sequence for `virtual_key`, or an empty string when the key produces
// text (handled via WM_CHAR) or is unknown. Modifiers use the xterm form CSI 1;<m> X.
// With `application_cursor_keys` (DECCKM, private mode 1) the plain arrows, Home and End are
// sent as ESC O X; with a modifier they keep the CSI 1;<m> X form.
std::string translate_virtual_key(unsigned virtual_key, bool ctrl_down, bool shift_down,
                                  bool application_cursor_keys);

// Same, with Alt as a modifier (xterm form: Alt adds 2 to the modifier code, so Alt+Left is CSI 1;3 D).
std::string translate_virtual_key(unsigned virtual_key, bool ctrl_down, bool shift_down, bool alt_down,
                                  bool application_cursor_keys);

}  // namespace witty
