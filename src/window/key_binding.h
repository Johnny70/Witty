// MODULE: window/key_binding
// RESPONSIBILITY: One user key binding ("map" line of witty.conf) and its text parser.
// DEPENDS ON: window/window_events.h
// EXPOSES: KeyBinding, parse_key_binding
#pragma once

#include <optional>
#include <string>

#include "window/window_events.h"

namespace witty {

// A shortcut that always holds Ctrl, Shift or both (plain keys belong to the shell).
// `command` empty = the shortcut is switched off (also when it is a built-in shortcut).
struct KeyBinding {
    unsigned virtual_key = 0;
    bool ctrl = false;
    bool shift = false;
    std::optional<Command> command;
};

// Parses the value of a "map" line: "<keys> <command>", for example "ctrl+shift+t new_tab",
// "ctrl+shift+f5 search" or "ctrl+shift+c none".
// Keys: ctrl and/or shift (at least one), then a letter, digit, f1-f12, tab, insert, pageup, pagedown,
// left, right, up, down, comma, period, open_bracket or close_bracket.
// Commands: the snake_case names of the Command enum (copy, paste, new_tab, ...) or none.
// Returns "" and fills `binding`, otherwise the reason it was rejected (`binding` is unchanged).
std::string parse_key_binding(const std::string& value, KeyBinding& binding);

}  // namespace witty
