// MODULE: tests/app/search_state_test
// RESPONSIBILITY: Test what typed bytes do in the search bar, and click counting.
// DEPENDS ON: app/search_state.h, app/click_counter.h
// EXPOSES: main
#include <string>

#include "app/click_counter.h"
#include "app/search_state.h"
#include "check.h"

namespace {

int test_typing_edits_the_query() {
    witty::SearchState search;
    search.begin();
    CHECK(search.active() && search.query().empty());
    CHECK(search.on_input("a") == witty::SearchAction::QueryChanged);
    CHECK(search.on_input("\xC3\xA5") == witty::SearchAction::QueryChanged);  // a-ring
    CHECK(search.query() == "a\xC3\xA5");
    CHECK(search.query_codepoints() == std::u32string(U"aå"));
    CHECK(search.on_input("\x7f") == witty::SearchAction::QueryChanged);
    CHECK(search.query() == "a");
    CHECK(search.on_input("\x7f") == witty::SearchAction::QueryChanged);
    CHECK(search.on_input("\x7f") == witty::SearchAction::None);  // already empty
    return 0;
}

int test_keys_move_between_matches_and_close() {
    witty::SearchState search;
    search.begin();
    CHECK(search.on_input("\r") == witty::SearchAction::FindOlder);
    CHECK(search.on_input("\x1b[A") == witty::SearchAction::FindOlder);
    CHECK(search.on_input("\x1bOB") == witty::SearchAction::FindNewer);
    CHECK(search.on_input("\x1b[C") == witty::SearchAction::None);  // other keys are ignored
    CHECK(search.on_input("\x01") == witty::SearchAction::None);
    CHECK(search.on_input("\x1b") == witty::SearchAction::Close);
    search.end();
    CHECK(!search.active());
    return 0;
}

int test_prompt_says_when_nothing_was_found() {
    witty::SearchState search;
    search.begin();
    CHECK(search.prompt() == "Search: _");
    search.on_input("x");
    CHECK(search.prompt() == "Search: x_   (not found)");
    witty::TextMatch match;
    search.set_match(match);
    CHECK(search.prompt() == "Search: x_");
    return 0;
}

int test_click_series() {
    witty::ClickCounter counter(500, 4);
    CHECK(counter.register_click(1000, 10, 10) == 1);
    CHECK(counter.register_click(1300, 12, 10) == 2);
    CHECK(counter.register_click(1600, 12, 11) == 3);
    CHECK(counter.register_click(1800, 12, 11) == 1);   // the fourth starts over
    CHECK(counter.register_click(2000, 12, 11) == 2);
    CHECK(counter.register_click(2700, 12, 11) == 1);   // too slow
    CHECK(counter.register_click(2800, 50, 11) == 1);   // too far away
    return 0;
}

}  // namespace

int main() {
    int failures = test_typing_edits_the_query() + test_keys_move_between_matches_and_close() +
                   test_prompt_says_when_nothing_was_found() + test_click_series();
    return failures == 0 ? 0 : 1;
}
