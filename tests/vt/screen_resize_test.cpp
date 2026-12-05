// MODULE: tests/vt/screen_resize_test
// RESPONSIBILITY: Test Screen resize with reflow, and copying of wrapped lines.
// DEPENDS ON: vt/screen.h, vt/parser.h, vt/selection_text.h
// EXPOSES: main
#include <memory>
#include <string>

#include "check.h"
#include "vt/parser.h"
#include "vt/screen.h"
#include "vt/selection_text.h"

namespace {

struct Terminal {
    explicit Terminal(int columns, int rows) : screen(columns, rows) {}
    witty::Screen screen;
    witty::Parser parser{screen, [](const std::string&) {}};
};

std::string row_text(const witty::Screen& screen, int row) {
    std::string text;
    for (int column = 0; column < screen.columns(); ++column) {
        text.push_back(static_cast<char>(screen.cell_at(column, row).codepoint));
    }
    return text;
}

int test_autowrap_marks_the_row_as_wrapped() {
    Terminal terminal(4, 3);
    terminal.parser.feed("abcdef\r\ngh");
    CHECK(terminal.screen.cell_at(3, 0).wrapped);
    CHECK(!terminal.screen.cell_at(3, 1).wrapped);
    return 0;
}

int test_narrowing_rewraps_and_widening_restores() {
    Terminal terminal(8, 4);
    terminal.parser.feed("abcdefgh" "ij");  // wraps once
    terminal.screen.resize(4, 4);
    CHECK(row_text(terminal.screen, 0) == "abcd");
    CHECK(row_text(terminal.screen, 1) == "efgh");
    CHECK(row_text(terminal.screen, 2) == "ij  ");
    CHECK(terminal.screen.cursor_row() == 2 && terminal.screen.cursor_column() == 2);
    terminal.screen.resize(8, 4);
    CHECK(row_text(terminal.screen, 0) == "abcdefgh");
    CHECK(row_text(terminal.screen, 1) == "ij      ");
    CHECK(terminal.screen.cursor_row() == 1 && terminal.screen.cursor_column() == 2);
    return 0;
}

int test_lines_that_no_longer_fit_move_into_the_scrollback() {
    Terminal terminal(8, 2);
    terminal.parser.feed("abcdefgh" "ij");
    terminal.screen.resize(4, 2);
    CHECK(terminal.screen.scrollback_lines() == 1);
    CHECK(terminal.screen.line_cell(0, 0).codepoint == U'a');
    CHECK(row_text(terminal.screen, 0) == "efgh");
    CHECK(row_text(terminal.screen, 1) == "ij  ");
    CHECK(terminal.screen.reflow_count() == 1);
    return 0;
}

int test_scrollback_is_reflowed_too() {
    Terminal terminal(4, 2);
    terminal.parser.feed("abcdefghij");  // abcd / efgh / ij: abcd is in the scrollback
    CHECK(terminal.screen.scrollback_lines() == 1);
    terminal.screen.resize(8, 2);
    CHECK(terminal.screen.scrollback_lines() == 0);
    CHECK(row_text(terminal.screen, 0) == "abcdefgh");
    CHECK(row_text(terminal.screen, 1) == "ij      ");
    return 0;
}

int test_alternate_screen_is_cropped_not_reflowed() {
    Terminal terminal(6, 2);
    terminal.parser.feed("\x1b[?1049habcdefgh");
    terminal.screen.resize(3, 2);
    CHECK(row_text(terminal.screen, 0) == "abc");
    CHECK(terminal.screen.reflow_count() == 0);
    return 0;
}

int test_screen_with_images_is_cropped_not_reflowed() {
    Terminal terminal(6, 2);
    terminal.parser.feed("abcdefgh");
    witty::Placement placement;
    placement.image = std::make_shared<const witty::Image>();
    CHECK(terminal.screen.graphics().add_placement(placement));
    terminal.screen.resize(3, 2);
    CHECK(terminal.screen.reflow_count() == 0);
    return 0;
}

int test_copying_a_wrapped_line_has_no_line_break() {
    Terminal terminal(4, 3);
    terminal.parser.feed("abcdefg\r\nxy");
    witty::Selection selection;
    selection.start({0, 0});
    selection.extend({2, 3});
    CHECK(witty::selected_text(terminal.screen, selection) == "abcdefg\nxy");
    return 0;
}

int test_copying_keeps_a_space_at_a_wrap_point() {
    Terminal terminal(4, 2);
    terminal.parser.feed("abc de");
    witty::Selection selection;
    selection.start({0, 0});
    selection.extend({1, 3});
    CHECK(witty::selected_text(terminal.screen, selection) == "abc de");
    return 0;
}

}  // namespace

int main() {
    int failures = test_autowrap_marks_the_row_as_wrapped() +
                   test_narrowing_rewraps_and_widening_restores() +
                   test_lines_that_no_longer_fit_move_into_the_scrollback() +
                   test_scrollback_is_reflowed_too() +
                   test_alternate_screen_is_cropped_not_reflowed() +
                   test_screen_with_images_is_cropped_not_reflowed() +
                   test_copying_a_wrapped_line_has_no_line_break() +
                   test_copying_keeps_a_space_at_a_wrap_point();
    return failures == 0 ? 0 : 1;
}
