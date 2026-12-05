// MODULE: tests/app/interaction_test
// RESPONSIBILITY: Test mouse selection, wheel scrolling and input reset in Interaction.
// DEPENDS ON: app/interaction.h
// EXPOSES: main
#include <string>

#include "app/interaction.h"
#include "check.h"

namespace {

constexpr float kCellWidth = 10.0f;
constexpr float kCellHeight = 20.0f;

void put_text(witty::Screen& screen, const char* text) {
    for (const char* character = text; *character != '\0'; ++character) {
        screen.put_codepoint(static_cast<char32_t>(*character));
    }
}

witty::MouseEvent mouse(witty::MouseAction action, int x, int y) {
    witty::MouseEvent event;
    event.action = action;
    event.x = x;
    event.y = y;
    return event;
}

int test_drag_selects_text() {
    witty::Screen screen(10, 2);
    put_text(screen, "hello");
    witty::Interaction interaction;
    interaction.on_mouse(screen, mouse(witty::MouseAction::Press, 5, 5), kCellWidth, kCellHeight);
    interaction.on_mouse(screen, mouse(witty::MouseAction::Move, 35, 5), kCellWidth, kCellHeight);
    interaction.on_mouse(screen, mouse(witty::MouseAction::Release, 35, 5), kCellWidth,
                         kCellHeight);
    CHECK(interaction.selected_text(screen) == "hell");
    return 0;
}

int test_move_without_press_selects_nothing() {
    witty::Screen screen(10, 2);
    put_text(screen, "hello");
    witty::Interaction interaction;
    interaction.on_mouse(screen, mouse(witty::MouseAction::Move, 35, 5), kCellWidth, kCellHeight);
    CHECK(interaction.selected_text(screen).empty());
    return 0;
}

int test_wheel_scrolls_three_lines_per_notch() {
    witty::Screen screen(4, 2);
    for (int index = 0; index < 10; ++index) {
        screen.carriage_return();
        screen.line_feed();
    }
    witty::Interaction interaction;
    interaction.on_wheel(screen, 1);
    CHECK(interaction.view().view_offset() == 3);
    interaction.on_wheel(screen, -1);
    CHECK(interaction.view().view_offset() == 0);
    return 0;
}

int test_page_commands_scroll_and_others_are_ignored() {
    witty::Screen screen(4, 3);
    for (int index = 0; index < 10; ++index) {
        screen.carriage_return();
        screen.line_feed();
    }
    witty::Interaction interaction;
    interaction.on_scroll_command(screen, witty::Command::ScrollPageUp);
    CHECK(interaction.view().view_offset() == 2);
    interaction.on_scroll_command(screen, witty::Command::Copy);
    CHECK(interaction.view().view_offset() == 2);
    interaction.on_scroll_command(screen, witty::Command::ScrollPageDown);
    CHECK(interaction.view().view_offset() == 0);
    return 0;
}

int test_sending_input_returns_to_bottom_and_clears_selection() {
    witty::Screen screen(10, 2);
    for (int index = 0; index < 6; ++index) {
        put_text(screen, "x");
        screen.carriage_return();
        screen.line_feed();
    }
    witty::Interaction interaction;
    interaction.on_wheel(screen, 1);
    interaction.on_mouse(screen, mouse(witty::MouseAction::Press, 0, 0), kCellWidth, kCellHeight);
    interaction.on_mouse(screen, mouse(witty::MouseAction::Release, 25, 0), kCellWidth,
                         kCellHeight);
    CHECK(!interaction.selected_text(screen).empty());
    interaction.on_input_sent();
    CHECK(interaction.view().view_offset() == 0);
    CHECK(interaction.selected_text(screen).empty());
    return 0;
}

int test_double_click_selects_word_and_triple_click_the_line() {
    witty::Screen screen(20, 2);
    put_text(screen, "foo bar baz");
    witty::Interaction interaction;
    witty::MouseEvent press = mouse(witty::MouseAction::Press, 45, 5);  // column 4: "bar"
    press.click_count = 2;
    interaction.on_mouse(screen, press, kCellWidth, kCellHeight);
    interaction.on_mouse(screen, mouse(witty::MouseAction::Release, 45, 5), kCellWidth, kCellHeight);
    CHECK(interaction.selected_text(screen) == "bar");
    press.click_count = 3;
    interaction.on_mouse(screen, press, kCellWidth, kCellHeight);
    interaction.on_mouse(screen, mouse(witty::MouseAction::Release, 45, 5), kCellWidth, kCellHeight);
    CHECK(interaction.selected_text(screen) == "foo bar baz");
    return 0;
}

int test_rectangular_press_selects_a_block() {
    witty::Screen screen(6, 3);
    put_text(screen, "abcdefghijkl");
    witty::Interaction interaction;
    witty::MouseEvent press = mouse(witty::MouseAction::Press, 15, 5);  // column 1, row 0
    press.rectangular = true;
    interaction.on_mouse(screen, press, kCellWidth, kCellHeight);
    interaction.on_mouse(screen, mouse(witty::MouseAction::Release, 35, 25), kCellWidth, kCellHeight);
    CHECK(interaction.selected_text(screen) == "bcd\nhij");
    return 0;
}

int test_show_match_selects_and_scrolls() {
    witty::Screen screen(10, 2);
    for (int index = 0; index < 8; ++index) {
        put_text(screen, "x");
        screen.carriage_return();
        screen.line_feed();
    }
    witty::Interaction interaction;
    interaction.show_match(screen, witty::LinePoint{1, 0}, witty::LinePoint{1, 0});
    CHECK(interaction.selected_text(screen) == "x");  // one cell is enough
    CHECK(interaction.view().view_offset() > 0);
    int top_visible = screen.scrollback_lines() - interaction.view().view_offset();
    CHECK(top_visible <= 1 && 1 < top_visible + screen.rows());
    return 0;
}

}  // namespace

int main() {
    int failures = test_drag_selects_text() + test_move_without_press_selects_nothing() +
                   test_wheel_scrolls_three_lines_per_notch() +
                   test_page_commands_scroll_and_others_are_ignored() +
                   test_sending_input_returns_to_bottom_and_clears_selection() +
                   test_double_click_selects_word_and_triple_click_the_line() +
                   test_rectangular_press_selects_a_block() + test_show_match_selects_and_scrolls();
    return failures == 0 ? 0 : 1;
}
