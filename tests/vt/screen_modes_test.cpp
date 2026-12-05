// MODULE: tests/vt/screen_modes_test
// RESPONSIBILITY: Test the DEC private modes 7, 6, 12, 1004 and 2026 on Screen and in the CSI dispatcher.
// DEPENDS ON: vt/screen.h, vt/csi_dispatch.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/csi_dispatch.h"
#include "vt/screen.h"

namespace {

void put_text(witty::Screen& screen, const char* text) {
    for (const char* character = text; *character != '\0'; ++character) {
        screen.put_codepoint(static_cast<char32_t>(*character));
    }
}

std::string send(witty::Screen& screen, char final_byte, std::vector<int> params, char marker = 0) {
    witty::CsiSequence sequence;
    sequence.final_byte = final_byte;
    sequence.params = std::move(params);
    sequence.private_marker = marker;
    std::string replies;
    witty::dispatch_csi(screen, sequence, [&](const std::string& text) { replies += text; });
    return replies;
}

int test_defaults() {
    witty::Screen screen(5, 3);
    CHECK(screen.modes().autowrap);
    CHECK(!screen.modes().origin);
    CHECK(!screen.modes().cursor_blink);
    CHECK(!screen.modes().focus_reporting);
    CHECK(!screen.modes().synchronized_output);
    return 0;
}

int test_autowrap_off_overwrites_last_column() {
    witty::Screen screen(3, 2);
    send(screen, 'l', {7}, '?');
    put_text(screen, "abcd");
    CHECK(screen.cell_at(0, 0).codepoint == U'a');
    CHECK(screen.cell_at(1, 0).codepoint == U'b');
    CHECK(screen.cell_at(2, 0).codepoint == U'd');
    CHECK(screen.cell_at(0, 1).codepoint == U' ');
    CHECK(screen.cursor_row() == 0 && screen.cursor_column() == 2);
    return 0;
}

int test_autowrap_on_again_wraps() {
    witty::Screen screen(3, 2);
    send(screen, 'l', {7}, '?');
    send(screen, 'h', {7}, '?');
    put_text(screen, "abcd");
    CHECK(screen.cell_at(0, 1).codepoint == U'd');
    return 0;
}

int test_turning_autowrap_off_drops_pending_wrap() {
    witty::Screen screen(3, 2);
    put_text(screen, "abc");
    send(screen, 'l', {7}, '?');
    put_text(screen, "x");
    CHECK(screen.cell_at(2, 0).codepoint == U'x');
    CHECK(screen.cell_at(0, 1).codepoint == U' ');
    return 0;
}

int test_origin_mode_positions_inside_scroll_region() {
    witty::Screen screen(10, 6);
    send(screen, 'r', {2, 4});
    send(screen, 'h', {6}, '?');
    CHECK(screen.cursor_row() == 1 && screen.cursor_column() == 0);
    send(screen, 'H', {1, 3});
    CHECK(screen.cursor_row() == 1 && screen.cursor_column() == 2);
    send(screen, 'H', {2, 1});
    CHECK(screen.cursor_row() == 2);
    send(screen, 'H', {99, 1});
    CHECK(screen.cursor_row() == 3);
    send(screen, 'd', {1});
    CHECK(screen.cursor_row() == 1);
    return 0;
}

int test_origin_mode_off_homes_and_uses_absolute_rows() {
    witty::Screen screen(10, 6);
    send(screen, 'r', {2, 4});
    send(screen, 'h', {6}, '?');
    send(screen, 'l', {6}, '?');
    CHECK(screen.cursor_row() == 0 && screen.cursor_column() == 0);
    send(screen, 'H', {6, 1});
    CHECK(screen.cursor_row() == 5);
    return 0;
}

int test_scroll_region_command_homes_to_region_top_in_origin_mode() {
    witty::Screen screen(10, 6);
    send(screen, 'h', {6}, '?');
    send(screen, 'r', {3, 5});
    CHECK(screen.cursor_row() == 2 && screen.cursor_column() == 0);
    return 0;
}

int test_cursor_report_is_relative_in_origin_mode() {
    witty::Screen screen(10, 6);
    send(screen, 'r', {3, 5});
    send(screen, 'h', {6}, '?');
    send(screen, 'H', {2, 4});
    CHECK(send(screen, 'n', {6}) == "\x1b[2;4R");
    send(screen, 'l', {6}, '?');
    send(screen, 'H', {2, 4});
    CHECK(send(screen, 'n', {6}) == "\x1b[2;4R");
    return 0;
}

int test_flag_modes() {
    witty::Screen screen(5, 3);
    send(screen, 'h', {12}, '?');
    send(screen, 'h', {1004}, '?');
    send(screen, 'h', {2026}, '?');
    CHECK(screen.modes().cursor_blink);
    CHECK(screen.modes().focus_reporting);
    CHECK(screen.modes().synchronized_output);
    send(screen, 'l', {12}, '?');
    send(screen, 'l', {1004}, '?');
    send(screen, 'l', {2026}, '?');
    CHECK(!screen.modes().cursor_blink);
    CHECK(!screen.modes().focus_reporting);
    CHECK(!screen.modes().synchronized_output);
    return 0;
}

int test_mouse_tracking_levels_and_sgr() {
    witty::Screen screen(5, 3);
    CHECK(screen.modes().mouse_tracking == witty::MouseTracking::Off && !screen.modes().mouse_sgr);
    send(screen, 'h', {1000}, '?');
    CHECK(screen.modes().mouse_tracking == witty::MouseTracking::Press);
    send(screen, 'h', {1002}, '?');
    CHECK(screen.modes().mouse_tracking == witty::MouseTracking::Drag);
    send(screen, 'h', {1003}, '?');
    CHECK(screen.modes().mouse_tracking == witty::MouseTracking::Any);
    send(screen, 'l', {1000}, '?');  // not the active level: stays on
    CHECK(screen.modes().mouse_tracking == witty::MouseTracking::Any);
    send(screen, 'l', {1003}, '?');
    CHECK(screen.modes().mouse_tracking == witty::MouseTracking::Off);
    send(screen, 'h', {1006}, '?');
    CHECK(screen.modes().mouse_sgr);
    send(screen, 'h', {1002}, '?');
    screen.reset();
    CHECK(screen.modes().mouse_tracking == witty::MouseTracking::Off && !screen.modes().mouse_sgr);
    return 0;
}

}  // namespace

int main() {
    int failures = test_defaults() + test_autowrap_off_overwrites_last_column() +
                   test_autowrap_on_again_wraps() + test_turning_autowrap_off_drops_pending_wrap() +
                   test_origin_mode_positions_inside_scroll_region() +
                   test_origin_mode_off_homes_and_uses_absolute_rows() +
                   test_scroll_region_command_homes_to_region_top_in_origin_mode() +
                   test_cursor_report_is_relative_in_origin_mode() + test_flag_modes() +
                   test_mouse_tracking_levels_and_sgr();
    return failures == 0 ? 0 : 1;
}
