// MODULE: window/window_events
// RESPONSIBILITY: Plain data types and handler set the window uses to report events.
// DEPENDS ON: standard library only
// EXPOSES: Command, MouseAction, MouseEvent, WindowHandlers
#pragma once

#include <functional>
#include <string>

namespace witty {

// Keyboard shortcuts that act on the terminal itself instead of being sent to the shell.
enum class Command {
    Copy,
    Paste,
    // Copies the current selection if there is one, else sends the interrupt byte (0x03) to the
    // shell - the usual Windows-terminal convention of binding this to plain Ctrl+C, without
    // losing Ctrl+C's other job of stopping a running program when nothing is selected.
    CopyOrInterrupt,
    ScrollPageUp,
    ScrollPageDown,
    NewTab,
    ClosePane,
    SplitRight,
    SplitDown,
    NextTab,
    PreviousTab,
    NextPane,
    PreviousPane,
    PaneWider,
    PaneNarrower,
    PaneTaller,
    PaneShorter,
    ZoomPane,
    SwapPaneWithPrevious,
    SwapPaneWithNext,
    RenameTab,
    MovePaneToNewTab,
    NewWindow,
    Search,
    PreviousPrompt,
    NextPrompt,
    NextLayout,
    OpenSettings,
    ShowWelcome
};

enum class MouseAction { Press, Move, Release };

// None = the mouse moved with no button held. Wheel notches arrive as WheelUp/WheelDown presses.
enum class MouseButton { Left, Middle, Right, None, WheelUp, WheelDown };

// Position in client pixels (may be outside the window while dragging).
struct MouseEvent {
    MouseAction action = MouseAction::Press;
    int x = 0;
    int y = 0;
    MouseButton button = MouseButton::Left;
    int click_count = 1;       // 2 = double click, 3 = triple click (filled in by the application)
    bool rectangular = false;  // a press that starts a rectangular selection (Alt held)
};

// Handlers run on the UI thread. Unset handlers are skipped.
struct WindowHandlers {
    std::function<void(int, int)> on_paint;            // client width, height
    std::function<void(const std::string&)> on_input;  // UTF-8 / escape bytes to send
    std::function<void(Command)> on_command;
    std::function<void(const MouseEvent&)> on_mouse;
    std::function<void(int)> on_wheel;                 // whole notches, positive = away from user
    std::function<void(int, int)> on_client_resized;   // client width, height in pixels
    std::function<void(int)> on_dpi_changed;           // new dpi of the window (96 = 100%)
    std::function<void()> on_wake;                     // posted via post_wake()
    std::function<void()> on_tick;                     // about every 100 ms while the window exists
    std::function<void(bool)> on_focus_changed;        // true = the window got keyboard focus
    std::function<int()> keyboard_flags;               // Kitty keyboard flags of the focused pane (0 = legacy keys)
    std::function<bool()> application_cursor_keys;     // true when the focused pane asked for DECCKM
};

}  // namespace witty
