// MODULE: tests/app/mouse_report_test
// RESPONSIBILITY: Test the byte form of mouse reports for each tracking level and encoding.
// DEPENDS ON: app/mouse_report.h
// EXPOSES: main
#include "app/mouse_report.h"
#include "check.h"

namespace {

using witty::MouseAction;
using witty::MouseButton;
using witty::MouseTracking;

witty::MouseReport report(MouseButton button, MouseAction action, int column, int row) {
    witty::MouseReport result;
    result.button = button;
    result.action = action;
    result.column = column;
    result.row = row;
    return result;
}

int test_sgr_press_and_release() {
    witty::MouseReport press = report(MouseButton::Left, MouseAction::Press, 4, 2);
    CHECK(witty::encode_mouse_report(press, MouseTracking::Press, true) == "\x1b[<0;5;3M");
    witty::MouseReport release = report(MouseButton::Left, MouseAction::Release, 4, 2);
    CHECK(witty::encode_mouse_report(release, MouseTracking::Press, true) == "\x1b[<0;5;3m");
    witty::MouseReport right = report(MouseButton::Right, MouseAction::Press, 0, 0);
    CHECK(witty::encode_mouse_report(right, MouseTracking::Press, true) == "\x1b[<2;1;1M");
    witty::MouseReport middle = report(MouseButton::Middle, MouseAction::Press, 0, 0);
    CHECK(witty::encode_mouse_report(middle, MouseTracking::Press, true) == "\x1b[<1;1;1M");
    return 0;
}

int test_legacy_press_and_release() {
    witty::MouseReport press = report(MouseButton::Left, MouseAction::Press, 4, 2);
    CHECK(witty::encode_mouse_report(press, MouseTracking::Press, false) == "\x1b[M %#");
    witty::MouseReport release = report(MouseButton::Left, MouseAction::Release, 4, 2);
    CHECK(witty::encode_mouse_report(release, MouseTracking::Press, false) == "\x1b[M#%#");
    return 0;
}

int test_legacy_drops_positions_it_cannot_write() {
    witty::MouseReport far_right = report(MouseButton::Left, MouseAction::Press, 222, 0);
    CHECK(witty::encode_mouse_report(far_right, MouseTracking::Press, false).size() == 6);
    witty::MouseReport too_far = report(MouseButton::Left, MouseAction::Press, 223, 0);
    CHECK(witty::encode_mouse_report(too_far, MouseTracking::Press, false).empty());
    CHECK(witty::encode_mouse_report(too_far, MouseTracking::Press, true) == "\x1b[<0;224;1M");
    return 0;
}

int test_modifiers_add_bits() {
    witty::MouseReport press = report(MouseButton::Left, MouseAction::Press, 0, 0);
    press.shift = true;
    press.alt = true;
    press.ctrl = true;
    CHECK(witty::encode_mouse_report(press, MouseTracking::Press, true) == "\x1b[<28;1;1M");
    return 0;
}

int test_motion_depends_on_tracking_level() {
    witty::MouseReport drag = report(MouseButton::Left, MouseAction::Move, 1, 1);
    witty::MouseReport hover = report(MouseButton::None, MouseAction::Move, 1, 1);
    CHECK(witty::encode_mouse_report(drag, MouseTracking::Press, true).empty());
    CHECK(witty::encode_mouse_report(drag, MouseTracking::Drag, true) == "\x1b[<32;2;2M");
    CHECK(witty::encode_mouse_report(hover, MouseTracking::Drag, true).empty());
    CHECK(witty::encode_mouse_report(hover, MouseTracking::Any, true) == "\x1b[<35;2;2M");
    CHECK(witty::encode_mouse_report(drag, MouseTracking::Off, true).empty());
    return 0;
}

int test_wheel_reports_only_presses() {
    witty::MouseReport up = report(MouseButton::WheelUp, MouseAction::Press, 0, 0);
    witty::MouseReport down = report(MouseButton::WheelDown, MouseAction::Press, 0, 0);
    witty::MouseReport up_release = report(MouseButton::WheelUp, MouseAction::Release, 0, 0);
    CHECK(witty::encode_mouse_report(up, MouseTracking::Press, true) == "\x1b[<64;1;1M");
    CHECK(witty::encode_mouse_report(down, MouseTracking::Press, true) == "\x1b[<65;1;1M");
    CHECK(witty::encode_mouse_report(up_release, MouseTracking::Press, true).empty());
    CHECK(witty::encode_mouse_report(up, MouseTracking::Off, true).empty());
    return 0;
}

int test_negative_positions_are_refused() {
    witty::MouseReport outside = report(MouseButton::Left, MouseAction::Press, -1, 0);
    CHECK(witty::encode_mouse_report(outside, MouseTracking::Press, true).empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_sgr_press_and_release() + test_legacy_press_and_release() +
                   test_legacy_drops_positions_it_cannot_write() + test_modifiers_add_bits() +
                   test_motion_depends_on_tracking_level() + test_wheel_reports_only_presses() +
                   test_negative_positions_are_refused();
    return failures == 0 ? 0 : 1;
}
