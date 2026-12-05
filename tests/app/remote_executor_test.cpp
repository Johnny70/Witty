// MODULE: tests/app/remote_executor_test
// RESPONSIBILITY: Test remote control requests against a Workspace with real cmd.exe sessions.
// DEPENDS ON: app/remote_executor.h, app/workspace.h
// EXPOSES: main
#include <string>

#include "app/pump_workspace.h"
#include "app/remote_executor.h"
#include "app/workspace.h"
#include "check.h"

namespace {

struct Fixture {
    Fixture() : workspace(config, L"cmd.exe", [] {}) {
        workspace.set_area(witty::Rect{0, 40, 800, 600}, 10.0f, 20.0f);
    }
    witty::Config config;
    witty::Workspace workspace;
};

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

int test_list_new_tab_split_and_select() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    CHECK(contains(witty::execute_remote_line(workspace, "new-tab"), "\"ok\":true,\"pane\":1"));
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "split-right"), "\"pane\":2"));
    pump_workspace(workspace);
    std::string listing = witty::execute_remote_line(workspace, "list");
    CHECK(contains(listing, "\"tabs\":1") && contains(listing, "\"id\":1") && contains(listing, "\"id\":2"));
    CHECK(contains(witty::execute_remote_line(workspace, "new-tab"), "\"ok\":true"));
    pump_workspace(workspace);
    CHECK(workspace.tab_count() == 2 && workspace.active_tab() == 1);
    CHECK(contains(witty::execute_remote_line(workspace, "select-tab index=1"), "\"ok\":true"));
    CHECK(workspace.active_tab() == 0);
    workspace.stop_all();
    return 0;
}

int test_send_text_reaches_the_shell_and_get_text_reads_it() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    witty::execute_remote_line(workspace, "new-tab");
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "send-text text=echo WITTY_REMOTE_OK\\r"), "\"ok\":true"));
    pump_workspace(workspace);
    pump_workspace(workspace);
    std::string text = witty::execute_remote_line(workspace, "get-text");
    CHECK(contains(text, "\"ok\":true") && contains(text, "WITTY_REMOTE_OK"));
    workspace.stop_all();
    return 0;
}

int test_close_pane_closes_the_focused_pane_only() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    witty::execute_remote_line(workspace, "new-tab");
    pump_workspace(workspace);
    witty::execute_remote_line(workspace, "split-right");
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "close-pane pane=1"), "only the focused pane"));
    CHECK(contains(witty::execute_remote_line(workspace, "list"), "\"id\":1"));
    CHECK(contains(witty::execute_remote_line(workspace, "close-pane pane=2"), "\"ok\":true"));
    pump_workspace(workspace);
    std::string listing = witty::execute_remote_line(workspace, "list");
    CHECK(contains(listing, "\"id\":1") && !contains(listing, "\"id\":2"));
    workspace.stop_all();
    return 0;
}

int test_send_text_to_a_named_pane() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    witty::execute_remote_line(workspace, "new-tab");
    pump_workspace(workspace);
    witty::execute_remote_line(workspace, "split-right");
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "send-text pane=1 text=echo FIRST_PANE_OK\\r"), "\"ok\":true"));
    pump_workspace(workspace);
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "get-text pane=1"), "FIRST_PANE_OK"));
    CHECK(!contains(witty::execute_remote_line(workspace, "get-text pane=2"), "FIRST_PANE_OK"));
    workspace.stop_all();
    return 0;
}

int test_errors_are_reported_not_executed() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    CHECK(contains(witty::execute_remote_line(workspace, "send-text text=x"), "\"ok\":false"));  // no pane yet
    witty::execute_remote_line(workspace, "new-tab");
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "get-text pane=99"), "no pane with that id"));
    CHECK(contains(witty::execute_remote_line(workspace, "select-tab index=5"), "no tab with that index"));
    CHECK(contains(witty::execute_remote_line(workspace, "close-pane pane=99"), "only the focused pane"));
    CHECK(contains(witty::execute_remote_line(workspace, "rm -rf"), "unknown command"));
    CHECK(workspace.tab_count() == 1);
    workspace.stop_all();
    return 0;
}

int test_ls_describes_tabs_panes_and_layout() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    witty::execute_remote_line(workspace, "new-tab");
    pump_workspace(workspace);
    witty::execute_remote_line(workspace, "split-down");
    pump_workspace(workspace);
    std::string listing = witty::execute_remote_line(workspace, "ls");
    CHECK(contains(listing, "\"active_tab\":1") && contains(listing, "\"index\":1"));
    CHECK(contains(listing, "\"layout\":{\"split\":\"down\",\"ratio\":0.50,\"first\":{\"pane\":1},\"second\":{\"pane\":2}}"));
    CHECK(contains(listing, "\"focused_pane\":2") && contains(listing, "\"panes\":[{\"id\":1"));
    workspace.stop_all();
    return 0;
}

int test_tab_commands_set_title_and_close_tab() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    witty::execute_remote_line(workspace, "new-tab");
    witty::execute_remote_line(workspace, "new-tab");
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "set-title index=1 text=build server"), "\"ok\":true"));
    CHECK(workspace.tab_title(0) == "build server");
    CHECK(contains(witty::execute_remote_line(workspace, "ls"), "\"title\":\"build server\""));
    CHECK(contains(witty::execute_remote_line(workspace, "set-title index=9 text=x"), "no tab with that index"));
    CHECK(contains(witty::execute_remote_line(workspace, "close-tab index=1"), "\"ok\":true"));
    CHECK(workspace.tab_count() == 1);
    workspace.stop_all();
    return 0;
}

int test_focus_and_resize_pane_by_id() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    witty::execute_remote_line(workspace, "new-tab");
    witty::execute_remote_line(workspace, "split-right");
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "focus-pane pane=1"), "\"ok\":true"));
    CHECK(workspace.focused_pane()->id == 1);
    CHECK(contains(witty::execute_remote_line(workspace, "focus-pane pane=9"), "no pane with that id"));
    CHECK(contains(witty::execute_remote_line(workspace, "resize-pane pane=1 axis=right amount=20"), "\"ok\":true"));
    CHECK(contains(witty::execute_remote_line(workspace, "ls"), "\"ratio\":0.70"));
    CHECK(contains(witty::execute_remote_line(workspace, "resize-pane pane=1 axis=down amount=5"), "no split on that axis"));
    workspace.stop_all();
    return 0;
}

int test_launch_starts_the_shell_in_the_given_folder() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    CHECK(contains(witty::execute_remote_line(workspace, "launch cwd=C:/Windows"), "\"pane\":1"));
    pump_workspace(workspace);
    pump_workspace(workspace);
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "get-text pane=1"), "Windows>"));
    return 0;
}

int test_launch_runs_a_command_and_send_key_presses_keys() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    CHECK(contains(witty::execute_remote_line(workspace, "launch text=echo LAUNCH_OK"), "\"pane\":1"));
    CHECK(contains(witty::execute_remote_line(workspace, "launch where=right"), "\"pane\":2"));
    pump_workspace(workspace);
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "get-text pane=1"), "LAUNCH_OK"));
    CHECK(contains(witty::execute_remote_line(workspace, "send-key pane=2 keys=x y"), "\"ok\":true"));
    CHECK(contains(witty::execute_remote_line(workspace, "send-key keys=hyper"), "unknown key"));
    pump_workspace(workspace);
    pump_workspace(workspace);
    pump_workspace(workspace);
    pump_workspace(workspace);
    CHECK(contains(witty::execute_remote_line(workspace, "get-text extent=all pane=2"), ">xy"));
    workspace.stop_all();
    return 0;
}

}  // namespace

int test_show_welcome_without_a_welcome_command_is_an_error() {
    Fixture fixture;
    witty::Workspace& workspace = fixture.workspace;
    std::string reply = witty::execute_remote_line(workspace, "show-welcome");
    CHECK(contains(reply, "\"ok\":false"));
    CHECK(contains(reply, "welcome screen is not available"));
    CHECK(workspace.tab_count() == 0);
    workspace.stop_all();
    return 0;
}

int main() {
    int failures = test_list_new_tab_split_and_select() + test_send_text_reaches_the_shell_and_get_text_reads_it() +
                   test_close_pane_closes_the_focused_pane_only() + test_send_text_to_a_named_pane() +
                   test_errors_are_reported_not_executed() + test_ls_describes_tabs_panes_and_layout() +
                   test_tab_commands_set_title_and_close_tab() + test_focus_and_resize_pane_by_id() +
                   test_launch_runs_a_command_and_send_key_presses_keys() + test_launch_starts_the_shell_in_the_given_folder() +
                   test_show_welcome_without_a_welcome_command_is_an_error();
    return failures == 0 ? 0 : 1;
}
