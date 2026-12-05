// MODULE: tests/app/workspace_layout_test
// RESPONSIBILITY: Test cycling through the ready-made layouts of a tab using real cmd.exe sessions.
// DEPENDS ON: app/workspace.h
// EXPOSES: main
#include <windows.h>

#include "app/workspace.h"
#include "check.h"

namespace {

constexpr wchar_t kShell[] = L"cmd.exe";

struct Fixture {
    Fixture() : workspace(config, kShell, [] {}) {
        workspace.set_area(witty::Rect{0, 40, 800, 600}, 10.0f, 20.0f);
    }
    witty::Config config;
    witty::Workspace workspace;
};

int test_cycle_layout_walks_through_the_kinds_and_ends_zoom() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.open_tab(error));
    workspace.cycle_layout();  // one pane: nothing happens
    CHECK(workspace.tab_info(0).layout.parts.empty());
    CHECK(workspace.split_focused(witty::SplitDirection::Right, error));
    CHECK(workspace.split_focused(witty::SplitDirection::Right, error));
    workspace.toggle_zoom();
    workspace.cycle_layout();  // tall: first pane left, the others stacked right
    witty::LayoutShape tall = workspace.tab_info(0).layout;
    CHECK(tall.direction == witty::SplitDirection::Right && tall.parts[0].parts.empty() && tall.parts[1].direction == witty::SplitDirection::Down);
    CHECK(workspace.placed_panes().size() == 3);  // the zoom ended
    workspace.cycle_layout();  // fat
    CHECK(workspace.tab_info(0).layout.direction == witty::SplitDirection::Down);
    workspace.cycle_layout();  // grid
    workspace.cycle_layout();  // horizontal
    workspace.cycle_layout();  // vertical
    witty::LayoutShape vertical = workspace.tab_info(0).layout;
    CHECK(vertical.direction == witty::SplitDirection::Down && vertical.parts[1].direction == witty::SplitDirection::Down);
    workspace.cycle_layout();  // back to tall
    CHECK(workspace.tab_info(0).layout.direction == witty::SplitDirection::Right);
    workspace.stop_all();
    return 0;
}

}  // namespace

int main() {
    int failures = test_cycle_layout_walks_through_the_kinds_and_ends_zoom();
    return failures == 0 ? 0 : 1;
}
