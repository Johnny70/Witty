// MODULE: render/crawl_scene
// RESPONSIBILITY: The flat picture the Star Wars crawl tilts away: the panes moved down so the typing line rests on the bottom edge.
// DEPENDS ON: render/scene_view.h
// EXPOSES: crawl_flat_scene
#pragma once

#include "render/scene_view.h"

namespace witty {

// A copy of `scene` without the tab bar (it is drawn flat afterwards) whose panes are moved down until the cursor line
// of the focused pane (the first pane when none has focus) rests on the bottom edge. Older lines then run away upward.
SceneView crawl_flat_scene(const SceneView& scene, float cell_height, float window_height);

}  // namespace witty
