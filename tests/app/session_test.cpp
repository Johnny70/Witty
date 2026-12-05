// MODULE: tests/app/session_test
// RESPONSIBILITY: Test Session output processing and replies without starting a process.
// DEPENDS ON: app/session.h
// EXPOSES: main
#include "app/session.h"
#include "check.h"

namespace {

int test_feed_output_updates_screen() {
    witty::Session session(10, 3, 100, [] {}, [] {});
    session.feed_output("hi\x1b[2;1Hx");
    CHECK(session.screen().cell_at(0, 0).codepoint == U'h');
    CHECK(session.screen().cell_at(0, 1).codepoint == U'x');
    return 0;
}

int test_process_pending_output_with_empty_queue() {
    witty::Session session(10, 3, 100, [] {}, [] {});
    CHECK(!session.process_pending_output());
    return 0;
}

int test_resize_changes_screen_size() {
    witty::Session session(10, 3, 100, [] {}, [] {});
    session.resize(20, 6);
    CHECK(session.screen().columns() == 20 && session.screen().rows() == 6);
    return 0;
}

int test_start_with_bad_command_reports_error() {
    witty::Session session(10, 3, 100, [] {}, [] {});
    std::string error;
    CHECK(!session.start(L"", L"", error));
    CHECK(!error.empty());
    return 0;
}

int test_host_events_are_handed_over_once() {
    witty::Session session(10, 3, 100, [] {}, [] {});
    session.feed_output("\x1b]52;c;aGk=\x07\x07\x07");
    CHECK(session.take_clipboard_write().value() == "hi");
    CHECK(!session.take_clipboard_write().has_value());
    CHECK(session.take_bell_count() == 2);
    CHECK(session.take_bell_count() == 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_feed_output_updates_screen() + test_process_pending_output_with_empty_queue() +
                   test_resize_changes_screen_size() + test_start_with_bad_command_reports_error() +
                   test_host_events_are_handed_over_once();
    return failures == 0 ? 0 : 1;
}
