// MODULE: config/live_settings
// RESPONSIBILITY: Implementation of with_live_settings.
// DEPENDS ON: config/live_settings.h
// EXPOSES: see live_settings.h
#include "config/live_settings.h"

namespace witty {

Config with_live_settings(const Config& running, const Config& reloaded) {
    Config result = running;
    result.theme = reloaded.theme;
    result.cursor_shape = reloaded.cursor_shape;
    result.cursor_blink = reloaded.cursor_blink;
    result.padding = reloaded.padding;
    result.screensaver_minutes = reloaded.screensaver_minutes;
    result.alt_sends_escape = reloaded.alt_sends_escape;
    result.confirm_multiline_paste = reloaded.confirm_multiline_paste;
    result.key_bindings = reloaded.key_bindings;
    return result;
}

}  // namespace witty
