// MODULE: tests/vt/csi_dispatch_test
// RESPONSIBILITY: Test execution of individual CSI sequences.
// DEPENDS ON: vt/csi_dispatch.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/csi_dispatch.h"

namespace {

witty::CsiSequence make_sequence(char final_byte, std::vector<int> params, char marker = 0) {
    witty::CsiSequence sequence;
    sequence.final_byte = final_byte;
    sequence.params = std::move(params);
    sequence.private_marker = marker;
    return sequence;
}

int test_cursor_position_is_one_based() {
    witty::Screen screen(10, 5);
    std::string replies;
    auto reply = [&](const std::string& text) { replies += text; };
    witty::dispatch_csi(screen, make_sequence('H', {3, 4}), reply);
    CHECK(screen.cursor_row() == 2 && screen.cursor_column() == 3);
    witty::dispatch_csi(screen, make_sequence('H', {}), reply);
    CHECK(screen.cursor_row() == 0 && screen.cursor_column() == 0);
    return 0;
}

int test_relative_movement_defaults_to_one() {
    witty::Screen screen(10, 5);
    auto reply = [](const std::string&) {};
    witty::dispatch_csi(screen, make_sequence('C', {}), reply);
    witty::dispatch_csi(screen, make_sequence('B', {0}), reply);
    CHECK(screen.cursor_column() == 1 && screen.cursor_row() == 1);
    witty::dispatch_csi(screen, make_sequence('C', {3}), reply);
    CHECK(screen.cursor_column() == 4);
    return 0;
}

int test_cursor_report_reply() {
    witty::Screen screen(10, 5);
    std::string replies;
    auto reply = [&](const std::string& text) { replies += text; };
    screen.move_cursor_to(2, 4);
    witty::dispatch_csi(screen, make_sequence('n', {6}), reply);
    CHECK(replies == "\x1b[3;5R");
    return 0;
}

int test_cursor_visibility_private_mode() {
    witty::Screen screen(10, 5);
    auto reply = [](const std::string&) {};
    witty::dispatch_csi(screen, make_sequence('l', {25}, '?'), reply);
    CHECK(!screen.cursor_visible());
    witty::dispatch_csi(screen, make_sequence('h', {25}, '?'), reply);
    CHECK(screen.cursor_visible());
    return 0;
}

int test_sgr_changes_screen_style() {
    witty::Screen screen(10, 5);
    auto reply = [](const std::string&) {};
    witty::dispatch_csi(screen, make_sequence('m', {1, 31}), reply);
    CHECK(screen.style().bold && screen.style().foreground.red == 197);
    return 0;
}

int test_scroll_region_command_homes_cursor() {
    witty::Screen screen(10, 5);
    auto reply = [](const std::string&) {};
    screen.move_cursor_to(3, 3);
    witty::dispatch_csi(screen, make_sequence('r', {2, 4}), reply);
    CHECK(screen.cursor_row() == 0 && screen.cursor_column() == 0);
    return 0;
}

int test_unknown_and_intermediate_sequences_ignored() {
    witty::Screen screen(10, 5);
    auto reply = [](const std::string&) {};
    screen.move_cursor_to(1, 1);
    witty::dispatch_csi(screen, make_sequence('~', {1}), reply);
    witty::CsiSequence with_intermediate = make_sequence('H', {5, 5});
    with_intermediate.intermediate = '!';
    witty::dispatch_csi(screen, with_intermediate, reply);
    CHECK(screen.cursor_row() == 1 && screen.cursor_column() == 1);
    return 0;
}

int test_bracketed_paste_private_mode() {
    witty::Screen screen(10, 5);
    auto reply = [](const std::string&) {};
    witty::dispatch_csi(screen, make_sequence('h', {2004}, '?'), reply);
    CHECK(screen.bracketed_paste());
    witty::dispatch_csi(screen, make_sequence('l', {2004}, '?'), reply);
    CHECK(!screen.bracketed_paste());
    return 0;
}

int test_application_cursor_keys_private_mode() {
    witty::Screen screen(10, 5);
    auto reply = [](const std::string&) {};
    CHECK(!screen.application_cursor_keys());
    witty::dispatch_csi(screen, make_sequence('h', {1}, '?'), reply);
    CHECK(screen.application_cursor_keys());
    witty::dispatch_csi(screen, make_sequence('l', {1}, '?'), reply);
    CHECK(!screen.application_cursor_keys());
    return 0;
}

}  // namespace

int main() {
    int failures = test_application_cursor_keys_private_mode() + test_bracketed_paste_private_mode() + test_cursor_position_is_one_based() +
                   test_relative_movement_defaults_to_one() + test_cursor_report_reply() +
                   test_cursor_visibility_private_mode() + test_sgr_changes_screen_style() +
                   test_scroll_region_command_homes_cursor() +
                   test_unknown_and_intermediate_sequences_ignored();
    return failures == 0 ? 0 : 1;
}
