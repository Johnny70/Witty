// MODULE: find/text_search
// RESPONSIBILITY: Implementation of find_text.
// DEPENDS ON: find/text_search.h, find/line_chars.h
// EXPOSES: see text_search.h
#include "find/text_search.h"

#include <cwctype>
#include <vector>

#include "find/line_chars.h"

namespace witty {

namespace {

enum class Side { Any, Before, After };

char32_t folded(char32_t codepoint) {
    if (codepoint < 0x10000) {
        return static_cast<char32_t>(std::towlower(static_cast<wint_t>(codepoint)));
    }
    return codepoint;
}

bool matches_at(const std::vector<TextChar>& chars, size_t start, const std::u32string& query) {
    if (start + query.size() > chars.size()) {
        return false;
    }
    for (size_t offset = 0; offset < query.size(); ++offset) {
        if (folded(chars[start + offset].codepoint) != folded(query[offset])) {
            return false;
        }
    }
    return true;
}

// The match of this line that is last (Older) or first (Newer) among those on `side` of
// `from_column`. A match at `from_column` counts as on either side only when `include_from` is set.
std::optional<TextMatch> match_in_line(const Screen& screen, int line, const std::u32string& query,
                                       int from_column, SearchDirection direction,
                                       bool include_from, Side side) {
    std::vector<TextChar> chars = line_chars(screen, line);
    std::optional<TextMatch> best;
    for (size_t start = 0; start < chars.size(); ++start) {
        if (!matches_at(chars, start, query)) {
            continue;
        }
        int column = chars[start].first.column;
        bool at_from = column == from_column;
        if (side == Side::Before && !(column < from_column || (include_from && at_from))) {
            continue;
        }
        if (side == Side::After && !(column > from_column || (include_from && at_from))) {
            continue;
        }
        TextMatch match{chars[start].first, chars[start + query.size() - 1].last};
        if (direction == SearchDirection::Newer) {
            return match;  // first one in reading order
        }
        best = match;  // Older: keep the last one
    }
    return best;
}

}  // namespace

std::optional<TextMatch> find_text(const Screen& screen, const std::u32string& query, LinePoint from,
                                   SearchDirection direction, bool include_from) {
    int total = screen.scrollback_lines() + screen.rows();
    if (query.empty() || total <= 0) {
        return std::nullopt;
    }
    int start_line = from.line < 0 ? 0 : (from.line >= total ? total - 1 : from.line);
    int step_direction = direction == SearchDirection::Older ? -1 : 1;
    Side near_side = direction == SearchDirection::Older ? Side::Before : Side::After;
    Side far_side = direction == SearchDirection::Older ? Side::After : Side::Before;
    for (int step = 0; step <= total; ++step) {
        int line = ((start_line + step * step_direction) % total + total) % total;
        std::optional<TextMatch> match;
        if (step == 0) {
            match = match_in_line(screen, line, query, from.column, direction, include_from, near_side);
        } else if (step == total) {
            // Back on the start line after wrapping: only matches on the other side of `from` are new.
            match = match_in_line(screen, line, query, from.column, direction, !include_from, far_side);
        } else {
            match = match_in_line(screen, line, query, from.column, direction, include_from, Side::Any);
        }
        if (match.has_value()) {
            return match;
        }
    }
    return std::nullopt;
}

}  // namespace witty
