// MODULE: tests/session/session_file_test
// RESPONSIBILITY: Test the session file format: round trip, limits and rejected input.
// DEPENDS ON: session/session_file.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "session/session_file.h"

namespace {

witty::LayoutShape leaf(int index) {
    witty::LayoutShape shape;
    shape.pane_id = index;
    return shape;
}

witty::SavedSession sample_session() {
    witty::SavedTab tab;
    tab.title = "build box";
    tab.focused_pane = 2;
    tab.panes = {{"C:/Work/My Project"}, {""}, {"C:/\xC3\xA5"}};
    witty::LayoutShape inner;
    inner.direction = witty::SplitDirection::Down;
    inner.ratio = 0.25f;
    inner.parts = {leaf(1), leaf(2)};
    tab.shape.direction = witty::SplitDirection::Right;
    tab.shape.ratio = 0.6f;
    tab.shape.parts = {leaf(0), inner};
    witty::SavedTab second;
    second.panes = {{"C:/"}};
    second.shape = leaf(0);
    witty::SavedSession session;
    session.active_tab = 1;
    session.tabs = {tab, second};
    return session;
}

int test_round_trip_keeps_everything() {
    witty::SavedSession original = sample_session();
    std::string text = witty::write_session_text(original);
    witty::SavedSession read;
    std::string error;
    CHECK(witty::parse_session_text(text, read, error));
    CHECK(read.active_tab == 1 && read.tabs.size() == 2);
    const witty::SavedTab& tab = read.tabs[0];
    CHECK(tab.title == "build box" && tab.focused_pane == 2 && tab.panes.size() == 3);
    CHECK(tab.panes[0].folder == "C:/Work/My Project" && tab.panes[1].folder.empty() && tab.panes[2].folder == "C:/\xC3\xA5");
    CHECK(tab.shape.direction == witty::SplitDirection::Right && tab.shape.ratio > 0.59f && tab.shape.ratio < 0.61f);
    CHECK(tab.shape.parts[0].pane_id == 0 && tab.shape.parts[1].direction == witty::SplitDirection::Down);
    CHECK(tab.shape.parts[1].parts[1].pane_id == 2);
    CHECK(read.tabs[1].shape.parts.empty() && read.tabs[1].title.empty());
    CHECK(witty::write_session_text(read) == text);
    return 0;
}

int test_text_is_one_tab_per_line() {
    std::string text = witty::write_session_text(sample_session());
    CHECK(text.compare(0, 26, "witty-session 1\nactive 1\nt") == 0);
    CHECK(text.find("tab 2 build%20box S R 600 P C:/Work/My%20Project S D 250 P - P C:/%C3%A5\n") != std::string::npos);
    CHECK(text.find("tab 0 - P C:/\n") != std::string::npos);
    return 0;
}

int test_bad_files_are_rejected_and_leave_nothing() {
    witty::SavedSession read;
    std::string error;
    const char* bad[] = {
        "",
        "witty-session 2\nactive 0\ntab 0 - P -\n",
        "witty-session 1\ntab 0 - P -\n",
        "witty-session 1\nactive 0\n",
        "witty-session 1\nactive 1\ntab 0 - P -\n",
        "witty-session 1\nactive 0\ntab 1 - P -\n",
        "witty-session 1\nactive 0\ntab 0 - P - P -\n",
        "witty-session 1\nactive 0\ntab 0 - S R 500 P -\n",
        "witty-session 1\nactive 0\ntab 0 - S X 500 P - P -\n",
        "witty-session 1\nactive 0\ntab 0 - S R 50 P - P -\n",
        "witty-session 1\nactive 0\ntab 0 - S R 950 P - P -\n",
        "witty-session 1\nactive 0\ntab 0 - P C:/a%zz\n",
        "witty-session 1\nactive 0\ntab 0 - P C:/a%0A\n",
        "witty-session 1\nactive 0\nnonsense\n",
        "witty-session 1\nactive 0\ntab x - P -\n",
    };
    for (const char* text : bad) {
        read = sample_session();
        CHECK(!witty::parse_session_text(text, read, error));
        CHECK(!error.empty() && read.tabs.empty());
    }
    return 0;
}

int test_limits_are_enforced() {
    witty::SavedSession read;
    std::string error;
    std::string many_tabs = "witty-session 1\nactive 0\n";
    for (int index = 0; index <= witty::kMaxSavedTabs; ++index) {
        many_tabs += "tab 0 - P -\n";
    }
    CHECK(!witty::parse_session_text(many_tabs, read, error));
    std::string long_folder = "witty-session 1\nactive 0\ntab 0 - P " + std::string(witty::kMaxSavedFolderBytes + 1, 'a') + "\n";
    CHECK(!witty::parse_session_text(long_folder, read, error));
    std::string too_big(witty::kMaxSessionFileBytes + 1, ' ');
    CHECK(!witty::parse_session_text(too_big, read, error));
    std::string exactly_max_tabs = "witty-session 1\nactive 63\n";
    for (int index = 0; index < witty::kMaxSavedTabs; ++index) {
        exactly_max_tabs += "tab 0 - P -\n";
    }
    CHECK(witty::parse_session_text(exactly_max_tabs, read, error) && read.tabs.size() == 64);
    return 0;
}

}  // namespace

int main() {
    int failures = test_round_trip_keeps_everything() + test_text_is_one_tab_per_line() +
                   test_bad_files_are_rejected_and_leave_nothing() + test_limits_are_enforced();
    return failures == 0 ? 0 : 1;
}
