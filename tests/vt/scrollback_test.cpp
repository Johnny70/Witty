// MODULE: tests/vt/scrollback_test
// RESPONSIBILITY: Test the bounded scrollback history and its counters.
// DEPENDS ON: vt/scrollback.h
// EXPOSES: main
#include <stdexcept>
#include <vector>

#include "check.h"
#include "vt/scrollback.h"

namespace {

std::vector<witty::Cell> make_line(char32_t first_codepoint) {
    witty::Cell cell;
    cell.codepoint = first_codepoint;
    return {cell, cell};
}

int test_invalid_limit_throws() {
    bool threw = false;
    try {
        witty::Scrollback scrollback(0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    return 0;
}

int test_push_and_read() {
    witty::Scrollback scrollback(5);
    scrollback.push_line(make_line(U'a'));
    scrollback.push_line(make_line(U'b'));
    CHECK(scrollback.size() == 2);
    CHECK(scrollback.cell_at(0, 1).codepoint == U'a');
    CHECK(scrollback.cell_at(1, 0).codepoint == U'b');
    CHECK(scrollback.pushed_total() == 2);
    return 0;
}

int test_outside_history_is_blank() {
    witty::Scrollback scrollback(5);
    scrollback.push_line(make_line(U'a'));
    CHECK(scrollback.cell_at(-1, 0).codepoint == U' ');
    CHECK(scrollback.cell_at(1, 0).codepoint == U' ');
    CHECK(scrollback.cell_at(0, 9).codepoint == U' ');
    return 0;
}

int test_oldest_line_is_dropped_at_limit() {
    witty::Scrollback scrollback(2);
    scrollback.push_line(make_line(U'a'));
    scrollback.push_line(make_line(U'b'));
    scrollback.push_line(make_line(U'c'));
    CHECK(scrollback.size() == 2);
    CHECK(scrollback.cell_at(0, 0).codepoint == U'b');
    CHECK(scrollback.cell_at(1, 0).codepoint == U'c');
    CHECK(scrollback.trimmed_total() == 1);
    CHECK(scrollback.pushed_total() == 3);
    return 0;
}

int test_clear_counts_as_trimmed() {
    witty::Scrollback scrollback(5);
    scrollback.push_line(make_line(U'a'));
    scrollback.push_line(make_line(U'b'));
    scrollback.clear();
    CHECK(scrollback.size() == 0);
    CHECK(scrollback.trimmed_total() == 2);
    return 0;
}

}  // namespace

int main() {
    int failures = test_invalid_limit_throws() + test_push_and_read() +
                   test_outside_history_is_blank() + test_oldest_line_is_dropped_at_limit() +
                   test_clear_counts_as_trimmed();
    return failures == 0 ? 0 : 1;
}
