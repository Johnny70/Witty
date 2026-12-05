// MODULE: render/scene_view
// RESPONSIBILITY: Plain description of one window frame (panes, tab bar, theme); the input of every renderer.
// DEPENDS ON: theme/theme.h, vt/screen.h, vt/selection.h, vt/graphics/visible_placements.h
// EXPOSES: FrameView, PaneView, SceneView
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "theme/theme.h"
#include "vt/graphics/visible_placements.h"
#include "vt/screen.h"
#include "vt/selection.h"

namespace witty {

struct FrameView {
    const Screen* screen = nullptr;
    int view_offset = 0;                    // lines scrolled back from the bottom
    const Selection* selection = nullptr;   // may be null
    bool cursor_blink_on = true;            // blink phase, used when the screen asks for a blinking cursor
};

// One terminal pane at a pixel position of the window.
struct PaneView {
    FrameView frame;
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    bool focused = false;
    std::vector<VisiblePlacement> placements;  // images in view, see vt/graphics
};

// Everything drawn in one window frame.
struct SceneView {
    std::vector<PaneView> panes;
    std::vector<std::wstring> tab_labels;
    std::wstring bar_prompt;  // when not empty it replaces the tabs in the tab bar (search, rename)
    int active_tab = 0;
    float tab_bar_height = 0.0f;  // 0 = no tab bar
    float window_width = 0.0f;
    bool mark_focused_pane = false;  // draw a border around the focused pane
    Theme theme;                     // window background and tab bar colors
    bool screensaver_running = false;  // draw the Matrix rain over the scene
    std::uint64_t effect_time_ms = 0;  // clock of the moving screen effects (retro); the same value gives the same picture
};

}  // namespace witty
