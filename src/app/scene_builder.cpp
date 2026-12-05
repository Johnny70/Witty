// MODULE: app/scene_builder
// RESPONSIBILITY: Implementation of build_scene.
// DEPENDS ON: app/scene_builder.h
// EXPOSES: see scene_builder.h
#include "app/scene_builder.h"

#include <string>

#include "text/text_encoding.h"
#include "vt/graphics/visible_placements.h"

namespace witty {

SceneView build_scene(const Workspace& workspace, int window_width, int tab_bar_height,
                      bool cursor_blink_on) {
    SceneView scene;
    scene.window_width = static_cast<float>(window_width);
    scene.tab_bar_height = static_cast<float>(tab_bar_height);
    scene.active_tab = workspace.active_tab();
    scene.theme = workspace.theme();
    for (int index = 0; index < workspace.tab_count(); ++index) {
        std::string title = workspace.tab_title(index);
        if (title.empty()) {
            scene.tab_labels.push_back(L"Tab " + std::to_wstring(index + 1));
        } else {
            scene.tab_labels.push_back(utf16_from_utf8(title));
        }
    }

    std::vector<PlacedPane> placed = workspace.placed_panes();
    scene.mark_focused_pane = placed.size() > 1;
    for (const PlacedPane& entry : placed) {
        PaneView view;
        view.frame.screen = &entry.pane->session.screen();
        view.frame.view_offset = entry.pane->interaction.view().view_offset();
        view.frame.selection = &entry.pane->interaction.view().selection();
        view.frame.cursor_blink_on = cursor_blink_on;
        view.x = static_cast<float>(entry.rect.x);
        view.y = static_cast<float>(entry.rect.y);
        view.width = static_cast<float>(entry.rect.width);
        view.height = static_cast<float>(entry.rect.height);
        view.focused = entry.focused;
        view.placements = visible_placements(*view.frame.screen, view.frame.view_offset);
        scene.panes.push_back(view);
    }
    return scene;
}

}  // namespace witty
