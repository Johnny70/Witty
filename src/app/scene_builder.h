// MODULE: app/scene_builder
// RESPONSIBILITY: Describe what the window shows (tab bar, panes) for the renderer.
// DEPENDS ON: app/workspace.h, render/scene_view.h
// EXPOSES: build_scene
#pragma once

#include "app/workspace.h"
#include "render/scene_view.h"

namespace witty {

// The returned views point into `workspace`; use them before the workspace changes.
// `cursor_blink_on` is the current blink phase for panes whose program asked for a blinking cursor.
SceneView build_scene(const Workspace& workspace, int window_width, int tab_bar_height,
                      bool cursor_blink_on);

}  // namespace witty
