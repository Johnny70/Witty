// MODULE: find/text_search
// RESPONSIBILITY: Find text in the scrollback and screen, ignoring letter case.
// DEPENDS ON: find/line_chars.h
// EXPOSES: TextMatch, SearchDirection, find_text
#pragma once

#include <optional>
#include <string>

#include "vt/screen.h"
#include "vt/selection.h"

namespace witty {

struct TextMatch {
    LinePoint first;
    LinePoint last;  // the last cell of the match, included
};

enum class SearchDirection { Older, Newer };

// Looks from `from` towards older or newer text and wraps around at the ends of the history.
// `from` itself counts as a hit only when `include_from` is set. Matches stay inside one row
// (a match that wraps over two rows is not found). Letter case is ignored. Returns nothing for an
// empty query or when the text is not there.
std::optional<TextMatch> find_text(const Screen& screen, const std::u32string& query, LinePoint from,
                                   SearchDirection direction, bool include_from);

}  // namespace witty
