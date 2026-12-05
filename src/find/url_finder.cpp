// MODULE: find/url_finder
// RESPONSIBILITY: Implementation of url_at.
// DEPENDS ON: find/url_finder.h, find/line_chars.h
// EXPOSES: see url_finder.h
#include "find/url_finder.h"

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <vector>

#include "find/line_chars.h"

namespace witty {

namespace {

constexpr std::string_view kSchemes[] = {"https://", "http://"};

bool is_url_character(char32_t codepoint) {
    if (codepoint <= 0x20 || codepoint >= 0x7f) {
        return false;
    }
    return std::string_view("<>\"'`|{}\\^").find(static_cast<char>(codepoint)) == std::string_view::npos;
}

bool starts_with_scheme_at(const std::vector<TextChar>& chars, size_t start, std::string_view scheme) {
    if (start + scheme.size() > chars.size()) {
        return false;
    }
    for (size_t offset = 0; offset < scheme.size(); ++offset) {
        if (chars[start + offset].codepoint != static_cast<char32_t>(scheme[offset])) {
            return false;
        }
    }
    return true;
}

size_t scheme_length_at(const std::vector<TextChar>& chars, size_t start) {
    for (std::string_view scheme : kSchemes) {
        if (starts_with_scheme_at(chars, start, scheme)) {
            return scheme.size();
        }
    }
    return 0;
}

bool is_trailing_punctuation(char32_t codepoint) {
    return std::string_view(".,;:!?").find(static_cast<char>(codepoint)) != std::string_view::npos;
}

std::ptrdiff_t count_of(const std::vector<TextChar>& chars, size_t first, size_t end, char32_t wanted) {
    return std::count_if(chars.begin() + static_cast<std::ptrdiff_t>(first),
                         chars.begin() + static_cast<std::ptrdiff_t>(end),
                         [wanted](const TextChar& entry) { return entry.codepoint == wanted; });
}

// Shortens `end` (one past the last character) while the URL ends in punctuation that belongs to the text around it.
size_t trimmed_end(const std::vector<TextChar>& chars, size_t first, size_t end) {
    while (end > first) {
        char32_t last = chars[end - 1].codepoint;
        bool unbalanced_paren = last == U')' && count_of(chars, first, end, U'(') < count_of(chars, first, end, U')');
        bool unbalanced_bracket = last == U']' && count_of(chars, first, end, U'[') < count_of(chars, first, end, U']');
        if (is_trailing_punctuation(last) || unbalanced_paren || unbalanced_bracket) {
            --end;
        } else {
            break;
        }
    }
    return end;
}

}  // namespace

std::optional<UrlAtPoint> url_at(const Screen& screen, LinePoint point) {
    std::vector<TextChar> chars;
    for (int line = logical_line_start(screen, point.line); line <= logical_line_end(screen, point.line); ++line) {
        std::vector<TextChar> row = line_chars(screen, line);
        chars.insert(chars.end(), row.begin(), row.end());
    }
    size_t clicked = chars.size();
    for (size_t index = 0; index < chars.size(); ++index) {
        if (chars[index].first <= point && point <= chars[index].last) {
            clicked = index;
        }
    }
    if (clicked == chars.size() || !is_url_character(chars[clicked].codepoint)) {
        return std::nullopt;
    }
    size_t run_first = clicked;
    while (run_first > 0 && is_url_character(chars[run_first - 1].codepoint)) {
        --run_first;
    }
    size_t run_end = clicked + 1;
    while (run_end < chars.size() && is_url_character(chars[run_end].codepoint)) {
        ++run_end;
    }
    for (size_t start = clicked + 1; start-- > run_first;) {
        size_t scheme_length = scheme_length_at(chars, start);
        if (scheme_length == 0) {
            continue;
        }
        size_t end = trimmed_end(chars, start, run_end);
        if (end <= start + scheme_length || clicked >= end) {
            return std::nullopt;
        }
        UrlAtPoint found;
        for (size_t index = start; index < end; ++index) {
            found.url.push_back(static_cast<char>(chars[index].codepoint));
        }
        found.first = chars[start].first;
        found.last = chars[end - 1].last;
        return found;
    }
    return std::nullopt;
}

}  // namespace witty
