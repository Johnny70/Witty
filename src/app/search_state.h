// MODULE: app/search_state
// RESPONSIBILITY: The state of the scrollback search bar: the typed query, the current match, and what typed bytes mean.
// DEPENDS ON: find/text_search.h
// EXPOSES: SearchAction, SearchState
#pragma once

#include <optional>
#include <string>

#include "find/text_search.h"

namespace witty {

enum class SearchAction {
    None,          // nothing to do
    QueryChanged,  // search again from the current match
    FindOlder,     // next match towards older text
    FindNewer,     // next match towards newer text
    Close          // leave the search, the match stays selected
};

class SearchState {
public:
    bool active() const;
    void begin();
    void end();

    // Typed bytes: text and Backspace edit the query, Enter and Up go to an older match, Down to a
    // newer one, Esc closes. Other keys are ignored.
    SearchAction on_input(const std::string& bytes);

    const std::string& query() const;
    std::u32string query_codepoints() const;
    const std::optional<TextMatch>& match() const;
    void set_match(const std::optional<TextMatch>& match);  // nothing = the query was not found
    // The text shown in the tab bar while searching.
    std::string prompt() const;

private:
    bool active_ = false;
    std::string query_;
    std::optional<TextMatch> match_;
};

}  // namespace witty
