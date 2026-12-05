// MODULE: window/kitty_key_map
// RESPONSIBILITY: Map a Windows virtual key to the Kitty key identity and read its text and modifiers.
// DEPENDS ON: window/kitty_key_encoder.h, Win32 (in the .cpp only)
// EXPOSES: kitty_key_for_virtual_key, build_kitty_event
#pragma once

#include <optional>

#include "window/kitty_key_encoder.h"

namespace witty {

// The Kitty key of `virtual_key`, or nothing for modifier keys, dead keys and unknown keys.
std::optional<KittyKey> kitty_key_for_virtual_key(unsigned virtual_key);

// Builds the event for the key that was just pressed or released, reading the current modifier and
// keyboard state. AltGr (reported by Windows as Ctrl+Alt) with text counts as no modifier.
// Returns nothing when the key has no Kitty identity.
std::optional<KittyKeyEvent> build_kitty_event(unsigned virtual_key, unsigned scan_code, KittyEventType type);

}  // namespace witty
