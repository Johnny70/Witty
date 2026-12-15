// MODULE: render/crawl_scene
// RESPONSIBILITY: Implementation of crawl_flat_scene.
// DEPENDS ON: render/crawl_scene.h
// EXPOSES: see crawl_scene.h
#include "render/crawl_scene.h"

namespace witty {

SceneView crawl_flat_scene(const SceneView& scene, float cell_height, float window_height) {
    SceneView moved = scene;
    moved.tab_bar_height = 0.0f;  // the tab bar is drawn flat afterwards
    if (moved.panes.empty() || moved.panes[0].frame.screen == nullptr) {
        return moved;
    }
    std::size_t lead = 0;
    for (std::size_t index = 0; index < moved.panes.size(); ++index) {
        if (moved.panes[index].focused) {
            lead = index;
            break;
        }
    }
    const PaneView& pane = moved.panes[lead];
    float cursor_bottom = pane.y + static_cast<float>(pane.frame.screen->cursor_row() + 1) * cell_height;
    float shift = window_height - cursor_bottom;
    if (shift <= 0.0f) {
        return moved;
    }
    for (PaneView& each : moved.panes) {
        each.y += shift;
    }
    return moved;
}

}  // namespace witty
