// MODULE: tests/app/pane_text_test
// RESPONSIBILITY: Test the text a screen gives for remote get-text (screen, scrollback, all).
// DEPENDS ON: app/pane_text.h
// EXPOSES: main
#include <string>

#include "app/pane_text.h"
#include "check.h"

namespace {

void put_text(witty::Screen& screen, const char* text) {
    for (const char* character = text; *character != '\0'; ++character) {
        screen.put_codepoint(static_cast<char32_t>(*character));
    }
}

void put_line(witty::Screen& screen, const char* text) {
    put_text(screen, text);
    screen.carriage_return();
    screen.line_feed();
}

int test_screen_extent_trims_rows_and_joins_with_newlines() {
    witty::Screen screen(8, 3);
    put_line(screen, "one");
    put_text(screen, "two");
    CHECK(witty::pane_text(screen, witty::TextExtent::Screen) == "one\ntwo\n");
    return 0;
}

int test_scrollback_and_all_extents() {
    witty::Screen screen(8, 2);
    put_line(screen, "one");
    put_line(screen, "two");
    put_line(screen, "three");
    put_text(screen, "four");
    CHECK(screen.scrollback_lines() == 2);
    CHECK(witty::pane_text(screen, witty::TextExtent::Scrollback) == "one\ntwo");
    CHECK(witty::pane_text(screen, witty::TextExtent::Screen) == "three\nfour");
    CHECK(witty::pane_text(screen, witty::TextExtent::All) == "one\ntwo\nthree\nfour");
    return 0;
}

int test_wrapped_rows_are_joined_without_newline() {
    witty::Screen screen(4, 3);
    put_text(screen, "abcdefg");
    CHECK(witty::pane_text(screen, witty::TextExtent::Screen) == "abcdefg\n");
    return 0;
}

}  // namespace

int main() {
    int failures = test_screen_extent_trims_rows_and_joins_with_newlines() + test_scrollback_and_all_extents() +
                   test_wrapped_rows_are_joined_without_newline();
    return failures == 0 ? 0 : 1;
}
