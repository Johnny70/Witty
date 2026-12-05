// MODULE: config/config
// RESPONSIBILITY: The settings Witty reads from witty.conf, with their defaults.
// DEPENDS ON: theme/theme.h, vt/terminal_modes.h, window/key_binding.h
// EXPOSES: StartupScreen, Config and the allowed ranges (kMinFontSize ... kMaxWindowSize)
#pragma once

#include <string>
#include <vector>

#include "theme/theme.h"
#include "vt/terminal_modes.h"
#include "window/key_binding.h"

namespace witty {

constexpr int kMinFontSize = 6;
constexpr int kMaxFontSize = 72;
constexpr int kMinScrollbackLines = 100;
constexpr int kMaxScrollbackLines = 100000;
constexpr int kMinWindowSize = 300;
constexpr int kMaxWindowSize = 10000;
constexpr int kMaxPadding = 100;
constexpr int kMaxScreensaverMinutes = 240;
constexpr int kMinEffectStrength = 10;
constexpr int kMaxEffectStrength = 200;
constexpr int kMaxBorderPercent = 15;

// When the welcome screen opens the first tab (src/welcome).
enum class StartupScreen { FirstTime, Always, Never };

// Where the official releases are published: the assets of the latest GitHub release (version.json and witty.zip).
#ifdef _WIN32
inline constexpr const char* kDefaultUpdateUrl = "https://github.com/Johnny70/Witty/releases/latest/download/version.json";
#else
inline constexpr const char* kDefaultUpdateUrl = "https://github.com/Johnny70/Witty/releases/latest/download/version-linux.json";
#endif

struct Config {
    std::string font_family;      // empty = Cascadia Mono, falling back to Consolas
    float font_size = 18.0f;      // pixels
    int scrollback_lines = 10000;
    int window_width = 1000;      // initial client size in pixels
    int window_height = 640;
    bool restore_session = false;  // save tabs and splits when the window closes and reopen them at start
    StartupScreen startup_screen = StartupScreen::FirstTime;  // the welcome screen in the first tab
    CursorShape cursor_shape = CursorShape::Block;  // the cursor until a program asks for another (DECSCUSR)
    bool cursor_blink = false;
    bool alt_sends_escape = true;        // Alt+character sends ESC and the character (Meta)
    bool confirm_multiline_paste = true;  // ask before pasting several lines into a program without bracketed paste
    bool check_for_updates = true;        // look for a newer version at start (asks before installing)
    std::string update_url = kDefaultUpdateUrl;  // https address of version.json; empty also means no check
    int screensaver_minutes = 0;  // idle minutes before the Matrix rain starts, 0 = never
    int padding = 0;              // pixels between the window edge and the terminal panes
    std::vector<KeyBinding> key_bindings;  // "map" lines in file order
    Theme theme;                  // foreground, background and the 16 ANSI colors
};

}  // namespace witty
