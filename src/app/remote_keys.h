// MODULE: app/remote_keys
// RESPONSIBILITY: Turn key names of the remote send-key command into the bytes a terminal receives.
// DEPENDS ON: window/key_translator.h
// EXPOSES: keys_to_bytes
#pragma once

#include <string>

namespace witty {

// `keys` is a space-separated list. A key is [ctrl+][alt+][shift+]<name> where <name> is one of
// enter tab esc backspace space up down left right home end pageup pagedown insert delete f1..f12,
// or a single ASCII character. ctrl+<letter> gives the control byte, alt+ prefixes ESC, shift+tab is
// CSI Z, and ctrl/shift with the cursor, editing and F keys use the xterm CSI forms. Returns false
// and fills `error` for an unknown key or a combination that has no encoding.
bool keys_to_bytes(const std::string& keys, bool application_cursor_keys, std::string& bytes, std::string& error);

}  // namespace witty
