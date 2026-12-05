// MODULE: tests/vt/keyboard_flags_test
// RESPONSIBILITY: Test the Kitty keyboard flag stack and its CSI sequences.
// DEPENDS ON: vt/keyboard_flags.h, vt/csi_dispatch.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/csi_dispatch.h"
#include "vt/keyboard_flags.h"

namespace {

witty::CsiSequence make_sequence(char marker, std::vector<int> params) {
    witty::CsiSequence sequence;
    sequence.final_byte = 'u';
    sequence.private_marker = marker;
    sequence.params = std::move(params);
    return sequence;
}

int test_push_pop_and_set() {
    witty::KeyboardFlagsStack stack;
    CHECK(stack.flags() == 0);
    stack.push(1);
    stack.push(9);
    CHECK(stack.flags() == 9);
    stack.set(2, 2);
    CHECK(stack.flags() == 11);
    stack.set(8, 3);
    CHECK(stack.flags() == 3);
    stack.set(16, 1);
    CHECK(stack.flags() == 16);
    stack.pop(1);
    CHECK(stack.flags() == 1);
    stack.pop(5);
    CHECK(stack.flags() == 0);
    return 0;
}

int test_stack_is_limited() {
    witty::KeyboardFlagsStack stack;
    for (int index = 0; index < 40; ++index) {
        stack.push(1);
    }
    stack.pop(100);
    CHECK(stack.flags() == 0);
    return 0;
}

int test_sequences_on_screen() {
    witty::Screen screen(10, 5);
    std::string replies;
    auto reply = [&](const std::string& text) { replies += text; };
    witty::dispatch_csi(screen, make_sequence('>', {5}), reply);
    CHECK(screen.keyboard_flags().flags() == 5);
    witty::dispatch_csi(screen, make_sequence('?', {}), reply);
    CHECK(replies == "\x1b[?5u");
    witty::dispatch_csi(screen, make_sequence('=', {2, 2}), reply);
    CHECK(screen.keyboard_flags().flags() == 7);
    witty::dispatch_csi(screen, make_sequence('<', {}), reply);
    CHECK(screen.keyboard_flags().flags() == 0);
    return 0;
}

int test_plain_csi_u_still_restores_cursor() {
    witty::Screen screen(10, 5);
    auto reply = [](const std::string&) {};
    witty::CsiSequence save;
    save.final_byte = 's';
    witty::dispatch_csi(screen, save, reply);
    screen.move_cursor_to(3, 4);
    witty::CsiSequence restore;
    restore.final_byte = 'u';
    witty::dispatch_csi(screen, restore, reply);
    CHECK(screen.cursor_row() == 0 && screen.cursor_column() == 0);
    CHECK(screen.keyboard_flags().flags() == 0);
    return 0;
}

int test_alternate_screen_has_its_own_stack() {
    witty::Screen screen(10, 5);
    auto reply = [](const std::string&) {};
    witty::dispatch_csi(screen, make_sequence('>', {1}), reply);
    screen.enter_alternate_screen();
    CHECK(screen.keyboard_flags().flags() == 0);
    witty::dispatch_csi(screen, make_sequence('>', {8}), reply);
    CHECK(screen.keyboard_flags().flags() == 8);
    screen.leave_alternate_screen();
    CHECK(screen.keyboard_flags().flags() == 1);
    screen.enter_alternate_screen();
    CHECK(screen.keyboard_flags().flags() == 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_push_pop_and_set() + test_stack_is_limited() + test_sequences_on_screen() +
                   test_plain_csi_u_still_restores_cursor() + test_alternate_screen_has_its_own_stack();
    return failures == 0 ? 0 : 1;
}
