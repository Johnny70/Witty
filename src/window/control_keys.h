// MODULE: window/control_keys
// RESPONSIBILITY: Bytes for keys that make control characters (Enter, Backspace, Tab, Esc, Ctrl+letter); Windows delivers these as WM_CHAR, SDL does not.
// DEPENDS ON: window/virtual_keys.h
// EXPOSES: translate_control_key
#pragma once

#include <string>

namespace witty {

// Enter "\r", Backspace DEL, Tab "\t" (Shift+Tab CSI Z), Esc ESC, Ctrl+A..Z 0x01..0x1A, Ctrl+Space NUL,
// Ctrl+[ ESC, Ctrl+] 0x1D. Alt adds a leading ESC (Meta). Any other key gives "".
std::string translate_control_key(unsigned virtual_key, bool ctrl_down, bool shift_down, bool alt_down);

}  // namespace witty
