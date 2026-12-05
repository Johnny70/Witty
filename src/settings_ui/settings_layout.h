// MODULE: settings_ui/settings_layout
// RESPONSIBILITY: Place the controls of the settings window and give them the system font at the window's dpi.
// DEPENDS ON: settings_ui/settings_state.h
// EXPOSES: kMinWindowWidth, kMinWindowHeight, layout_controls, apply_system_font
#pragma once

#include "settings_ui/settings_state.h"

namespace witty {

// Smallest client size at 96 dpi that still shows every control.
constexpr int kMinWindowWidth = 760;
constexpr int kMinWindowHeight = 520;

// Moves every control for a client area of `width` x `height` pixels (state.dpi decides the spacing).
void layout_controls(SettingsState& state, int width, int height);

// Replaces state.font with the system message font for state.dpi and sets it on every control.
void apply_system_font(SettingsState& state);

}  // namespace witty
