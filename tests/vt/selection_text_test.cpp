// MODULE: tests/vt/selection_text_test
// RESPONSIBILITY: Test extraction of selected text including scrollback and blank trimming.
// DEPENDS ON: vt/selection_text.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/selection_text.h"

namespace {

void put_text(witty::Screen& screen, const char* text) {
    for (const char* character = text; *character != '\0'; ++character) {
        screen.put_codepoint(static_cast<char32_t>(*character));
    }
}

int test_inactive_selection_gives_empty_text() {
    witty::Screen screen(5, 2);
    witty::Selection selection;
    CHECK(witty::selected_text(screen, selection).empty());
    return 0;
}

int test_two_lines_and_trailing_blank_trim() {
    witty::Screen screen(5, 2);
    put_text(screen, "abc");
    screen.carriage_return();
    screen.line_feed();
    put_text(screen, "de");
    witty::Selection selection;
    selection.start({0, 1});
    selection.extend({1, 1});
    CHECK(witty::selected_text(screen, selection) == "bc\nde");
    selection.start({0, 0});
    selection.extend({0, 4});
    CHECK(witty::selected_text(screen, selection) == "abc");
    return 0;
}

int test_selection_reaches_into_scrollback() {
    witty::Screen screen(3, 2);
    put_text(screen, "a");
    screen.carriage_return();
    screen.line_feed();
    put_text(screen, "b");
    screen.carriage_return();
    screen.line_feed();
    put_text(screen, "c");
    CHECK(screen.scrollback_lines() == 1);
    witty::Selection selection;
    selection.start({0, 0});
    selection.extend({2, 2});
    CHECK(witty::selected_text(screen, selection) == "a\nb\nc");
    return 0;
}

int test_non_ascii_is_encoded_as_utf8() {
    witty::Screen screen(4, 1);
    screen.put_codepoint(0xE9);
    witty::Selection selection;
    selection.start({0, 0});
    selection.extend({0, 3});
    CHECK(witty::selected_text(screen, selection) == "\xC3\xA9");
    return 0;
}

int test_rectangle_text_is_the_block() {
    witty::Screen screen(6, 3);
    put_text(screen, "abcdef");
    put_text(screen, "ghijkl");
    put_text(screen, "mn");
    witty::Selection selection;
    selection.start({0, 1}, true);
    selection.extend({2, 3});
    CHECK(witty::selected_text(screen, selection) == "bcd\nhij\nn");
    return 0;
}

}  // namespace

int main() {
    int failures = test_inactive_selection_gives_empty_text() +
                   test_two_lines_and_trailing_blank_trim() +
                   test_selection_reaches_into_scrollback() + test_non_ascii_is_encoded_as_utf8() +
                   test_rectangle_text_is_the_block();
    return failures == 0 ? 0 : 1;
}
