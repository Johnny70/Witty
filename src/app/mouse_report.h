// MODULE: app/mouse_report
// RESPONSIBILITY: Encode a mouse event as the bytes a program that asked for mouse reporting expects.
// DEPENDS ON: vt/terminal_modes.h, window/window_events.h
// EXPOSES: MouseReport, encode_mouse_report
#pragma once

#include <string>

#include "vt/terminal_modes.h"
#include "window/window_events.h"

namespace witty {

struct MouseReport {
    MouseButton button = MouseButton::Left;  // None = motion without a button
    MouseAction action = MouseAction::Press;
    int column = 0;  // 0-based cell
    int row = 0;     // 0-based cell
    bool shift = false;
    bool ctrl = false;
    bool alt = false;
};

// Returns the report, or an empty string when the tracking level does not want this event
// (for example motion at level Press) or the position cannot be written in the legacy form
// (columns and rows above 222 need ?1006).
std::string encode_mouse_report(const MouseReport& report, MouseTracking tracking, bool sgr);

}  // namespace witty
