// MODULE: vt/terminal_modes
// RESPONSIBILITY: The DEC private mode flags of a Screen that are plain on/off switches.
// DEPENDS ON: standard library
// EXPOSES: TerminalModes
#pragma once

namespace witty {

// DECSCUSR cursor shapes. Whether the cursor blinks is TerminalModes::cursor_blink.
enum class CursorShape { Block, Underline, Bar };

// Which mouse events a program wants (?1000, ?1002, ?1003). Off means the terminal keeps the mouse.
enum class MouseTracking { Off, Press, Drag, Any };

struct TerminalModes {
    bool autowrap = true;              // ?7: a character at the last column wraps to the next line
    bool origin = false;               // ?6: cursor positions are relative to the scroll region
    bool cursor_blink = false;         // ?12: the host may blink the cursor
    bool focus_reporting = false;      // ?1004: the host reports window focus as ESC [ I / ESC [ O
    bool synchronized_output = false;  // ?2026: the host holds back painting until the mode is reset
    MouseTracking mouse_tracking = MouseTracking::Off;  // ?1000 press and release, ?1002 + drag, ?1003 + all motion
    bool mouse_sgr = false;            // ?1006: mouse reports use the SGR form (no coordinate limit)
    bool application_keypad = false;   // ESC = / ESC >: the program wants application keypad mode
    CursorShape cursor_shape = CursorShape::Block;  // DECSCUSR
};

}  // namespace witty
