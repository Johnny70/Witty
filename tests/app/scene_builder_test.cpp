// MODULE: tests/app/scene_builder_test
// RESPONSIBILITY: Test that the scene describes tabs and panes of the workspace.
// DEPENDS ON: app/scene_builder.h
// EXPOSES: main
#include "app/scene_builder.h"
#include "app/pump_workspace.h"
#include "check.h"

namespace {

int test_scene_lists_tabs_and_marks_focus() {
    witty::Config config;
    witty::Workspace workspace(config, L"cmd.exe", [] {});
    workspace.set_area(witty::Rect{0, 30, 800, 570}, 10.0f, 20.0f);
    std::string error;
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);

    witty::SceneView single = witty::build_scene(workspace, 800, 30, true);
    CHECK(single.tab_labels.size() == 2 && !single.tab_labels[1].empty());  // the shell may set a title
    CHECK(single.active_tab == 1 && single.panes.size() == 1);
    CHECK(!single.mark_focused_pane);

    CHECK(workspace.split_focused(witty::SplitDirection::Right, error));

    pump_workspace(workspace);
    witty::SceneView split = witty::build_scene(workspace, 800, 30, true);
    CHECK(split.panes.size() == 2 && split.mark_focused_pane);
    CHECK(!split.panes[0].focused && split.panes[1].focused);
    CHECK(split.panes[0].y == 30.0f && split.panes[0].width + split.panes[1].width < 800.0f);
    workspace.stop_all();
    return 0;
}

int test_tab_label_uses_title_of_focused_pane() {
    witty::Config config;
    witty::Workspace workspace(config, L"cmd.exe", [] {});
    workspace.set_area(witty::Rect{0, 30, 800, 570}, 10.0f, 20.0f);
    std::string error;
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);
    workspace.focused_pane()->session.feed_output("\x1b]0;build \xC3\xA5\x07");
    witty::SceneView scene = witty::build_scene(workspace, 800, 30, true);
    CHECK(scene.tab_labels.size() == 1 && scene.tab_labels[0] == L"build \u00e5");
    workspace.focused_pane()->session.feed_output("\x1b]0;\x07");
    scene = witty::build_scene(workspace, 800, 30, true);
    CHECK(scene.tab_labels[0] == L"Tab 1");
    workspace.stop_all();
    return 0;
}

}  // namespace

int main() {
    int failures = test_scene_lists_tabs_and_marks_focus() + test_tab_label_uses_title_of_focused_pane();
    return failures == 0 ? 0 : 1;
}
