// MODULE: tests/app/workspace_test
// RESPONSIBILITY: Test tabs, splits, focus and pane removal using real cmd.exe sessions.
// DEPENDS ON: app/workspace.h
// EXPOSES: main
#include <windows.h>

#include "app/workspace.h"
#include "app/pump_workspace.h"
#include "check.h"

namespace {

constexpr wchar_t kShell[] = L"cmd.exe";
constexpr int kExitWaitMilliseconds = 10000;

struct Fixture {
    Fixture() : workspace(config, kShell, [] {}) {
        workspace.set_area(witty::Rect{0, 40, 800, 600}, 10.0f, 20.0f);
    }
    witty::Config config;
    witty::Workspace workspace;
};

int test_open_tab_fills_area() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);
    CHECK(workspace.tab_count() == 1 && workspace.active_tab() == 0);
    CHECK(workspace.focused_pane()->session.screen().columns() == 80);
    CHECK(workspace.focused_pane()->session.screen().rows() == 30);
    workspace.stop_all();
    return 0;
}

int test_split_and_focus_cycle() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);
    int first_id = workspace.focused_pane()->id;
    CHECK(workspace.split_focused(witty::SplitDirection::Right, error));
    pump_workspace(workspace);
    CHECK(workspace.placed_panes().size() == 2);
    int second_id = workspace.focused_pane()->id;
    CHECK(second_id != first_id);
    workspace.focus_pane_relative(1);
    CHECK(workspace.focused_pane()->id == first_id);
    workspace.focus_pane_relative(-1);
    CHECK(workspace.focused_pane()->id == second_id);
    workspace.stop_all();
    return 0;
}

int test_focus_pane_at_uses_pixel_position() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);
    CHECK(workspace.split_focused(witty::SplitDirection::Right, error));
    pump_workspace(workspace);
    witty::Pane* left = workspace.focus_pane_at(10, 100);
    witty::Pane* right = workspace.focus_pane_at(790, 100);
    CHECK(left != nullptr && right != nullptr && left != right);
    CHECK(workspace.focused_pane() == right);
    CHECK(workspace.focus_pane_at(10, 5) == nullptr);  // inside the tab bar
    workspace.stop_all();
    return 0;
}

int test_close_pane_then_tab() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);
    CHECK(workspace.split_focused(witty::SplitDirection::Down, error));
    pump_workspace(workspace);
    workspace.close_focused_pane();
    CHECK(workspace.placed_panes().size() == 1 && workspace.tab_count() == 1);
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);
    CHECK(workspace.tab_count() == 2 && workspace.active_tab() == 1);
    workspace.close_focused_pane();
    CHECK(workspace.tab_count() == 1 && workspace.active_tab() == 0);
    workspace.close_focused_pane();
    CHECK(workspace.empty());
    return 0;
}

int test_tab_selection_wraps() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);
    CHECK(workspace.open_tab(error));
    pump_workspace(workspace);
    workspace.select_tab_relative(1);
    CHECK(workspace.active_tab() == 0);
    workspace.select_tab_relative(-1);
    CHECK(workspace.active_tab() == 1);
    workspace.select_tab(7);  // out of range: ignored
    CHECK(workspace.active_tab() == 1);
    workspace.stop_all();
    return 0;
}

int test_exited_shell_removes_pane_and_tab() {
    witty::Config config;
    witty::Workspace workspace(config, L"cmd.exe /c exit", [] {});
    workspace.set_area(witty::Rect{0, 40, 800, 600}, 10.0f, 20.0f);
    std::string error;
    CHECK(workspace.open_tab(error));
    DWORD start = GetTickCount();
    while (!workspace.empty() && GetTickCount() - start < kExitWaitMilliseconds) {
        workspace.process_output();
        Sleep(20);
    }
    CHECK(workspace.empty());
    return 0;
}

int test_layout_editing() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.open_tab(error));
    CHECK(workspace.split_focused(witty::SplitDirection::Right, error));
    pump_workspace(workspace);
    int second_id = workspace.focused_pane()->id;

    workspace.toggle_zoom();
    CHECK(workspace.placed_panes().size() == 1);
    CHECK(workspace.placed_panes()[0].rect.width == 800);
    workspace.toggle_zoom();
    CHECK(workspace.placed_panes().size() == 2);

    workspace.resize_focused(witty::SplitDirection::Right, 0.1f);
    CHECK(workspace.placed_panes()[1].rect.width > workspace.placed_panes()[0].rect.width);

    workspace.swap_focused(-1);
    CHECK(workspace.placed_panes()[0].pane->id == second_id);

    CHECK(!workspace.begin_divider_drag(5, 100));
    int gap_x = workspace.placed_panes()[0].rect.x + workspace.placed_panes()[0].rect.width + 1;
    CHECK(workspace.begin_divider_drag(gap_x, 100));
    CHECK(workspace.dragging_divider());
    workspace.drag_divider_to(200, 100);
    workspace.end_divider_drag();
    CHECK(!workspace.dragging_divider());
    CHECK(workspace.placed_panes()[0].rect.width < 220 && workspace.placed_panes()[0].rect.width > 180);
    workspace.stop_all();
    return 0;
}

int test_tab_editing() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.open_tab(error));
    CHECK(workspace.open_tab(error));
    CHECK(workspace.open_tab(error));
    int third_pane_id = workspace.focused_pane()->id;
    CHECK(workspace.active_tab() == 2);

    workspace.move_tab(2, 0);  // the active tab moves and stays active
    CHECK(workspace.active_tab() == 0 && workspace.focused_pane()->id == third_pane_id);
    workspace.move_tab(0, 9);  // out of range: nothing happens
    CHECK(workspace.active_tab() == 0);

    workspace.set_tab_title(0, "build");
    CHECK(workspace.tab_title(0) == "build");
    workspace.set_tab_title(0, "");
    CHECK(workspace.tab_title(0) != "build");

    CHECK(!workspace.move_focused_pane_to_new_tab());  // single pane
    CHECK(workspace.split_focused(witty::SplitDirection::Right, error));
    int split_pane_id = workspace.focused_pane()->id;
    CHECK(workspace.move_focused_pane_to_new_tab());
    CHECK(workspace.tab_count() == 4 && workspace.active_tab() == 3);
    CHECK(workspace.focused_pane()->id == split_pane_id);
    workspace.select_tab(0);
    CHECK(workspace.placed_panes().size() == 1);

    workspace.close_tab(3);
    CHECK(workspace.tab_count() == 3);
    workspace.close_tab(0);
    CHECK(workspace.tab_count() == 2 && workspace.active_tab() == 0);
    workspace.stop_all();
    return 0;
}

}  // namespace

bool screen_has_text(const witty::Screen& screen, const std::u32string& wanted) {
    for (int row = 0; row < screen.rows(); ++row) {
        std::u32string line;
        for (int column = 0; column < screen.columns(); ++column) {
            line += screen.cell_at(column, row).codepoint == 0 ? U' ' : screen.cell_at(column, row).codepoint;
        }
        if (line.find(wanted) != std::u32string::npos) {
            return true;
        }
    }
    return false;
}

int test_welcome_tab_needs_a_command_and_runs_it() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(!workspace.open_welcome_tab(error));
    CHECK(!error.empty() && workspace.tab_count() == 0);
    workspace.set_welcome_command(L"cmd.exe /d /c \"echo WELCOME_MARK & cmd.exe\"");
    error.clear();
    CHECK(workspace.open_welcome_tab(error));
    pump_workspace(workspace);
    CHECK(workspace.tab_count() == 1);
    CHECK(screen_has_text(workspace.focused_pane()->session.screen(), U"WELCOME_MARK"));
    workspace.stop_all();
    return 0;
}

int main() {
    int failures = test_open_tab_fills_area() + test_split_and_focus_cycle() +
                   test_focus_pane_at_uses_pixel_position() + test_close_pane_then_tab() +
                   test_tab_selection_wraps() + test_exited_shell_removes_pane_and_tab() +
                   test_layout_editing() + test_tab_editing() + test_welcome_tab_needs_a_command_and_runs_it();
    return failures == 0 ? 0 : 1;
}
