// MODULE: window/command_translator
// RESPONSIBILITY: Decide whether a key press is a terminal command (copy, paste, scroll).
// DEPENDS ON: window/window_events.h, window/key_binding.h, Win32 VK_ constants (in the .cpp only)
// EXPOSES: translate_command
#pragma once

#include <optional>
#include <vector>

#include "window/key_binding.h"
#include "window/window_events.h"

namespace witty {

// Ctrl+Shift+C copy, Ctrl+Shift+V or Shift+Insert paste, Shift+PageUp/PageDown scroll,
// Ctrl+Shift+T new tab, Ctrl+Shift+W close pane (last pane closes the tab),
// Ctrl+Shift+D split right, Ctrl+Shift+E split down, Ctrl+Tab / Ctrl+Shift+Tab next/previous
// tab, Ctrl+Shift+] / Ctrl+Shift+[ next/previous pane.
// Returns nullopt for every other key.
std::optional<Command> translate_command(unsigned virtual_key, bool ctrl_down, bool shift_down);

// Like the above, but a binding of `bindings` with the same key and modifiers decides first (the
// last matching one wins; a binding without a command switches the shortcut off).
std::optional<Command> translate_command(unsigned virtual_key, bool ctrl_down, bool shift_down,
                                         const std::vector<KeyBinding>& bindings);

}  // namespace witty
