// MODULE: config/live_settings
// RESPONSIBILITY: Say which settings of witty.conf a running Witty can switch without a restart.
// DEPENDS ON: config/config.h
// EXPOSES: with_live_settings
#pragma once

#include "config/config.h"

namespace witty {

// Returns `running` with the settings that can change while Witty runs taken from `reloaded`:
// colors (theme), cursor_shape, cursor_blink, padding, alt_sends_escape, confirm_multiline_paste and the `map` key bindings.
// Font, scrollback, window size and restore_session stay as they were at start.
Config with_live_settings(const Config& running, const Config& reloaded);

}  // namespace witty
