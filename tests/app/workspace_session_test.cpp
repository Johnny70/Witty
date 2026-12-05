// MODULE: tests/app/workspace_session_test
// RESPONSIBILITY: Test capturing and restoring tabs and splits using real cmd.exe sessions.
// DEPENDS ON: app/workspace.h
// EXPOSES: main
#include <windows.h>

#include "app/pump_workspace.h"
#include "app/workspace.h"
#include "check.h"
#include "pty/shell_locator.h"

namespace {

constexpr wchar_t kShell[] = L"cmd.exe";

struct Fixture {
    Fixture() : workspace(config, kShell, [] {}) {
        workspace.set_area(witty::Rect{0, 40, 800, 600}, 10.0f, 20.0f);
    }
    witty::Config config;
    witty::Workspace workspace;
};

witty::LayoutShape leaf(int index) {
    witty::LayoutShape shape;
    shape.pane_id = index;
    return shape;
}

witty::SavedSession two_tabs() {
    witty::SavedTab first;
    first.title = "one";
    first.focused_pane = 1;
    first.panes = {{"C:/Windows"}, {""}};
    first.shape.direction = witty::SplitDirection::Down;
    first.shape.ratio = 0.3f;
    first.shape.parts = {leaf(0), leaf(1)};
    witty::SavedTab second;
    second.panes = {{"C:/this/does/not/exist"}};
    second.shape = leaf(0);
    witty::SavedSession session;
    session.active_tab = 0;
    session.tabs = {first, second};
    return session;
}

int test_restore_builds_tabs_splits_and_focus() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.restore_session(two_tabs(), error) == 2);
    pump_workspace(workspace);
    pump_workspace(workspace);
    pump_workspace(workspace);
    CHECK(workspace.tab_count() == 2 && workspace.active_tab() == 0);
    witty::TabInfo info = workspace.tab_info(0);
    CHECK(info.title == "one" && info.layout.parts.size() == 2 && info.layout.direction == witty::SplitDirection::Down);
    CHECK(info.layout.ratio > 0.29f && info.layout.ratio < 0.31f);
    CHECK(info.focused_pane_id == info.layout.parts[1].pane_id);
    workspace.stop_all();
    return 0;
}

int test_restore_starts_shells_in_the_saved_folder() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.restore_session(two_tabs(), error) == 2);
    for (int round = 0; round < 4; ++round) {
        pump_workspace(workspace);
    }
    witty::TabInfo info = workspace.tab_info(0);
    witty::Pane* in_windows = workspace.find_pane(info.layout.parts[0].pane_id);
    CHECK(in_windows != nullptr);
    bool found = false;
    for (int line = 0; line < 6 && !found; ++line) {
        std::string text;
        for (int column = 0; column < 40; ++column) {
            char32_t codepoint = in_windows->session.screen().cell_at(column, line).codepoint;
            text += codepoint >= 32 && codepoint < 127 ? static_cast<char>(codepoint) : ' ';
        }
        found = text.find("Windows>") != std::string::npos;
    }
    CHECK(found);
    workspace.stop_all();
    return 0;
}

int test_capture_describes_what_was_restored() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.restore_session(two_tabs(), error) == 2);
    workspace.select_tab(1);
    witty::SavedSession captured = workspace.capture_session();
    CHECK(captured.active_tab == 1 && captured.tabs.size() == 2);
    CHECK(captured.tabs[0].title == "one" && captured.tabs[0].focused_pane == 1 && captured.tabs[0].panes.size() == 2);
    CHECK(captured.tabs[0].shape.direction == witty::SplitDirection::Down);
    CHECK(captured.tabs[0].shape.parts[0].pane_id == 0 && captured.tabs[0].shape.parts[1].pane_id == 1);
    CHECK(captured.tabs[1].panes.size() == 1 && captured.tabs[1].shape.parts.empty());
    workspace.stop_all();
    return 0;
}

int test_restore_adds_after_existing_tabs_and_activates_the_saved_one() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string error;
    CHECK(workspace.open_tab(error));
    witty::SavedSession session = two_tabs();
    session.active_tab = 1;
    CHECK(workspace.restore_session(session, error) == 2);
    CHECK(workspace.tab_count() == 3 && workspace.active_tab() == 2);
    workspace.stop_all();
    return 0;
}

int test_active_folder_is_empty_until_the_shell_reports_one() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    CHECK(workspace.active_folder().empty());
    std::string error;
    CHECK(workspace.open_tab(error));
    CHECK(workspace.active_folder().empty());  // cmd.exe sends no OSC 7
    workspace.stop_all();
    return 0;
}

// The whole chain with the real PowerShell command: prompt wrapper -> OSC 7 through ConPTY -> active_folder.
int test_real_powershell_reports_its_folder() {
    std::wstring shell = witty::find_default_shell_command();
    CHECK(!shell.empty());
    witty::Config config;
    witty::Workspace workspace(config, shell, [] {});
    workspace.set_area(witty::Rect{0, 40, 800, 600}, 10.0f, 20.0f);
    std::string error;
    CHECK(workspace.open_tab(error, "C:/Windows"));
    constexpr int kMaxRounds = 30;
    int round = 0;
    while (workspace.active_folder().empty() && round < kMaxRounds) {
        pump_workspace(workspace);
        ++round;
    }
    CHECK(workspace.active_folder() == "C:/Windows");
    workspace.stop_all();
    return 0;
}

}  // namespace

int main() {
    int failures = test_restore_builds_tabs_splits_and_focus() + test_restore_starts_shells_in_the_saved_folder() +
                   test_capture_describes_what_was_restored() +
                   test_restore_adds_after_existing_tabs_and_activates_the_saved_one() +
                   test_active_folder_is_empty_until_the_shell_reports_one() + test_real_powershell_reports_its_folder();
    return failures == 0 ? 0 : 1;
}
