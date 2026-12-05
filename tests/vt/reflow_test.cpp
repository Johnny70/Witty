// MODULE: tests/vt/reflow_test
// RESPONSIBILITY: Test re-wrapping of lines to a new width.
// DEPENDS ON: vt/reflow.h
// EXPOSES: main
#include <stdexcept>
#include <string>
#include <vector>

#include "check.h"
#include "vt/reflow.h"

namespace {

using Row = std::vector<witty::Cell>;

Row make_row(const std::string& text, int columns, bool wrapped) {
    Row row(static_cast<size_t>(columns));
    for (size_t index = 0; index < text.size(); ++index) {
        row[index].codepoint = static_cast<char32_t>(text[index]);
    }
    row.back().wrapped = wrapped;
    return row;
}

std::string row_text(const Row& row) {
    std::string text;
    for (const witty::Cell& cell : row) {
        text.push_back(static_cast<char>(cell.codepoint));
    }
    return text;
}

int test_wrapped_rows_join_and_cut_again() {
    std::vector<Row> lines = {make_row("abcd", 4, true), make_row("ef", 4, false)};
    witty::ReflowResult result = witty::reflow_lines(lines, 1, 1, 0, 3);
    CHECK(result.lines.size() == 2);
    CHECK(row_text(result.lines[0]) == "abc");
    CHECK(result.lines[0][2].wrapped);
    CHECK(row_text(result.lines[1]) == "def");
    CHECK(!result.lines[1][2].wrapped);
    CHECK(result.cursor_line == 1 && result.cursor_column == 2);  // still after the f
    return 0;
}

int test_widening_joins_rows_into_one() {
    std::vector<Row> lines = {make_row("abcd", 4, true), make_row("ef", 4, false)};
    witty::ReflowResult result = witty::reflow_lines(lines, 1, 1, 0, 8);
    CHECK(result.lines.size() == 1);
    CHECK(row_text(result.lines[0]) == "abcdef  ");
    CHECK(!result.lines[0][3].wrapped);
    CHECK(result.cursor_line == 0 && result.cursor_column == 5);
    return 0;
}

int test_hard_line_breaks_stay() {
    std::vector<Row> lines = {make_row("ab", 4, false), make_row("cd", 4, false)};
    witty::ReflowResult result = witty::reflow_lines(lines, 1, 0, 0, 8);
    CHECK(result.lines.size() == 2);
    CHECK(row_text(result.lines[0]) == "ab      ");
    CHECK(row_text(result.lines[1]) == "cd      ");
    return 0;
}

int test_empty_lines_after_cursor_are_dropped() {
    std::vector<Row> lines = {make_row("ab", 4, false), make_row("", 4, false),
                              make_row("", 4, false)};
    witty::ReflowResult result = witty::reflow_lines(lines, 0, 2, 0, 4);
    CHECK(result.lines.size() == 1);
    CHECK(result.cursor_line == 0 && result.cursor_column == 2);
    return 0;
}

int test_wide_character_is_not_split() {
    Row first = make_row("ab", 4, false);
    first[2].codepoint = 0x4E2D;
    first[2].wide = true;
    first[3].continuation = true;
    std::vector<Row> lines = {first};
    witty::ReflowResult result = witty::reflow_lines(lines, 0, 0, 0, 3);
    CHECK(result.lines.size() == 2);
    CHECK(result.lines[0][2].wrapped && result.lines[0][2].codepoint == U' ');  // padding
    CHECK(result.lines[1][0].wide && result.lines[1][1].continuation);
    return 0;
}

int test_padding_before_wide_character_is_removed_when_joining() {
    Row first = make_row("ab", 3, true);  // the last cell is padding
    Row second(3);
    second[0].codepoint = 0x4E2D;
    second[0].wide = true;
    second[1].continuation = true;
    witty::ReflowResult result = witty::reflow_lines({first, second}, 1, 0, 0, 6);
    CHECK(result.lines.size() == 1);
    CHECK(result.lines[0][2].wide && result.lines[0][2].codepoint == 0x4E2D);
    return 0;
}

int test_cursor_past_content_is_kept() {
    std::vector<Row> lines = {make_row("ab", 4, false)};
    witty::ReflowResult result = witty::reflow_lines(lines, 0, 3, 0, 2);
    CHECK(result.lines.size() == 2);
    CHECK(result.cursor_line == 1 && result.cursor_column == 1);
    return 0;
}

int test_anchor_line_is_found_again() {
    std::vector<Row> lines = {make_row("ab", 4, false), make_row("cdef", 4, true),
                              make_row("gh", 4, false)};
    witty::ReflowResult narrow = witty::reflow_lines(lines, 2, 0, 2, 2);
    CHECK(narrow.anchor_line == 3);  // ab / cd / ef / gh: the old third row starts "gh"
    witty::ReflowResult wide = witty::reflow_lines(lines, 2, 0, 2, 8);
    CHECK(wide.anchor_line == 1);  // "cdefgh" is one row
    return 0;
}

int test_invalid_arguments_throw() {
    std::vector<Row> lines = {make_row("ab", 4, false)};
    bool narrow_threw = false;
    bool cursor_threw = false;
    try {
        witty::reflow_lines(lines, 0, 0, 0, 1);
    } catch (const std::invalid_argument&) {
        narrow_threw = true;
    }
    try {
        witty::reflow_lines(lines, 5, 0, 0, 4);
    } catch (const std::invalid_argument&) {
        cursor_threw = true;
    }
    CHECK(narrow_threw && cursor_threw);
    return 0;
}

}  // namespace

int main() {
    int failures = test_wrapped_rows_join_and_cut_again() + test_widening_joins_rows_into_one() +
                   test_hard_line_breaks_stay() + test_empty_lines_after_cursor_are_dropped() +
                   test_wide_character_is_not_split() +
                   test_padding_before_wide_character_is_removed_when_joining() +
                   test_cursor_past_content_is_kept() + test_anchor_line_is_found_again() +
                   test_invalid_arguments_throw();
    return failures == 0 ? 0 : 1;
}
