// MODULE: tests/find/find_test
// RESPONSIBILITY: Test text search, URL detection, word and line extent on a Screen.
// DEPENDS ON: find/text_search.h, find/url_finder.h, find/word_bounds.h, vt/parser.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "find/text_search.h"
#include "find/url_finder.h"
#include "find/word_bounds.h"
#include "vt/parser.h"

namespace {

struct Terminal {
    explicit Terminal(int columns = 20) : screen(columns, 4) {}
    witty::Screen screen;
    witty::Parser parser{screen, [](const std::string&) {}};
};

using witty::LinePoint;
using witty::SearchDirection;

int test_search_older_newer_and_wrap() {
    Terminal terminal;
    terminal.parser.feed("hello world\r\nfoo Hello\r\nbar");
    auto first = witty::find_text(terminal.screen, U"hello", LinePoint{3, 0}, SearchDirection::Older, false);
    CHECK(first.has_value() && first->first.line == 1 && first->first.column == 4);
    CHECK(first->last.line == 1 && first->last.column == 8);
    auto second = witty::find_text(terminal.screen, U"hello", first->first, SearchDirection::Older, false);
    CHECK(second.has_value() && second->first.line == 0 && second->first.column == 0);
    auto wrapped = witty::find_text(terminal.screen, U"hello", second->first, SearchDirection::Older, false);
    CHECK(wrapped.has_value() && wrapped->first.line == 1);
    auto newer = witty::find_text(terminal.screen, U"hello", LinePoint{0, 0}, SearchDirection::Newer, false);
    CHECK(newer.has_value() && newer->first.line == 1);
    return 0;
}

int test_search_inside_one_line() {
    Terminal terminal;
    terminal.parser.feed("hello world");
    auto before = witty::find_text(terminal.screen, U"o", LinePoint{0, 7}, SearchDirection::Older, false);
    CHECK(before.has_value() && before->first.column == 4);
    auto same = witty::find_text(terminal.screen, U"o", LinePoint{0, 7}, SearchDirection::Older, true);
    CHECK(same.has_value() && same->first.column == 7);
    auto only_match = witty::find_text(terminal.screen, U"w", LinePoint{0, 6}, SearchDirection::Older, false);
    CHECK(only_match.has_value() && only_match->first.column == 6);  // wraps back to itself
    return 0;
}

int test_search_misses_and_wide_characters() {
    Terminal terminal;
    terminal.parser.feed("a\xE6\xBC\xA2" "b");  // a, a wide character, b
    CHECK(!witty::find_text(terminal.screen, U"zzz", LinePoint{0, 0}, SearchDirection::Newer, true).has_value());
    CHECK(!witty::find_text(terminal.screen, U"", LinePoint{0, 0}, SearchDirection::Newer, true).has_value());
    auto after_wide = witty::find_text(terminal.screen, U"b", LinePoint{0, 0}, SearchDirection::Newer, true);
    CHECK(after_wide.has_value() && after_wide->first.column == 3);
    auto wide = witty::find_text(terminal.screen, U"漢", LinePoint{0, 0}, SearchDirection::Newer, true);
    CHECK(wide.has_value() && wide->first.column == 1 && wide->last.column == 2);
    return 0;
}

int test_url_detection() {
    Terminal terminal(60);
    terminal.parser.feed("see https://example.com/a?b=1, ok\r\n(https://x.org/p_(q)) end");
    auto url = witty::url_at(terminal.screen, LinePoint{0, 10});
    CHECK(url.has_value() && url->url == "https://example.com/a?b=1");
    CHECK(url->first.column == 4 && url->last.column == 28);
    CHECK(!witty::url_at(terminal.screen, LinePoint{0, 0}).has_value());
    CHECK(!witty::url_at(terminal.screen, LinePoint{0, 30}).has_value());  // on the comma
    auto parens = witty::url_at(terminal.screen, LinePoint{1, 5});
    CHECK(parens.has_value() && parens->url == "https://x.org/p_(q)");
    return 0;
}

int test_url_over_wrapped_rows() {
    Terminal terminal;
    terminal.parser.feed("https://example.com/very/long/path");
    auto url = witty::url_at(terminal.screen, LinePoint{1, 3});
    CHECK(url.has_value() && url->url == "https://example.com/very/long/path");
    CHECK(url->first.line == 0 && url->last.line == 1);
    return 0;
}

int test_word_and_line_extent() {
    Terminal terminal;
    terminal.parser.feed("foo/bar-baz  qux (x)");
    witty::TextRange word = witty::word_at(terminal.screen, LinePoint{0, 2});
    CHECK(word.first.column == 0 && word.last.column == 10);
    witty::TextRange spaces = witty::word_at(terminal.screen, LinePoint{0, 11});
    CHECK(spaces.first.column == 11 && spaces.last.column == 12);
    witty::TextRange other = witty::word_at(terminal.screen, LinePoint{0, 17});
    CHECK(other.first.column == 17 && other.last.column == 17);
    witty::TextRange nothing = witty::word_at(terminal.screen, LinePoint{2, 5});
    CHECK(nothing.first.column == 0 && nothing.last.column == 19);  // an empty row is one run of spaces
    return 0;
}

int test_logical_line_follows_wrapping() {
    Terminal terminal;
    terminal.parser.feed("https://example.com/very/long/path\r\nnext");
    witty::TextRange line = witty::logical_line_at(terminal.screen, LinePoint{0, 5});
    CHECK(line.first.line == 0 && line.first.column == 0);
    CHECK(line.last.line == 1 && line.last.column == 13);
    witty::TextRange next = witty::logical_line_at(terminal.screen, LinePoint{2, 0});
    CHECK(next.first.line == 2 && next.last.column == 3);
    return 0;
}

}  // namespace

int main() {
    int failures = test_search_older_newer_and_wrap() + test_search_inside_one_line() +
                   test_search_misses_and_wide_characters() + test_url_detection() +
                   test_url_over_wrapped_rows() + test_word_and_line_extent() +
                   test_logical_line_follows_wrapping();
    return failures == 0 ? 0 : 1;
}
