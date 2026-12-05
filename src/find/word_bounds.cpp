// MODULE: find/word_bounds
// RESPONSIBILITY: Implementation of word_at and logical_line_at.
// DEPENDS ON: find/word_bounds.h, find/line_chars.h
// EXPOSES: see word_bounds.h
#include "find/word_bounds.h"

#include <string_view>
#include <vector>

#include "find/line_chars.h"

namespace witty {

namespace {

enum class CharKind { Space, Word, Other };

CharKind kind_of(char32_t codepoint) {
    if (codepoint == U' ' || codepoint == 0) {
        return CharKind::Space;
    }
    bool ascii_word = (codepoint >= U'a' && codepoint <= U'z') || (codepoint >= U'A' && codepoint <= U'Z') ||
                      (codepoint >= U'0' && codepoint <= U'9');
    bool extra_word = codepoint < 0x80 && codepoint > 0x20 &&
                      std::string_view("@-./_~?&=%+#:").find(static_cast<char>(codepoint)) != std::string_view::npos;
    if (ascii_word || extra_word || codepoint >= 0x80) {
        return CharKind::Word;
    }
    return CharKind::Other;
}

}  // namespace

TextRange word_at(const Screen& screen, LinePoint point) {
    std::vector<TextChar> chars = line_chars(screen, point.line);
    TextRange range{point, point};
    size_t clicked = chars.size();
    for (size_t index = 0; index < chars.size(); ++index) {
        if (chars[index].first.column <= point.column && point.column <= chars[index].last.column) {
            clicked = index;
        }
    }
    if (clicked == chars.size()) {
        return range;
    }
    CharKind kind = kind_of(chars[clicked].codepoint);
    size_t first = clicked;
    while (first > 0 && kind_of(chars[first - 1].codepoint) == kind) {
        --first;
    }
    size_t last = clicked;
    while (last + 1 < chars.size() && kind_of(chars[last + 1].codepoint) == kind) {
        ++last;
    }
    return TextRange{chars[first].first, chars[last].last};
}

TextRange logical_line_at(const Screen& screen, LinePoint point) {
    int first_row = logical_line_start(screen, point.line);
    int last_row = logical_line_end(screen, point.line);
    std::vector<TextChar> last_chars = line_chars(screen, last_row);
    int last_column = 0;
    for (const TextChar& entry : last_chars) {
        if (kind_of(entry.codepoint) != CharKind::Space) {
            last_column = entry.last.column;
        }
    }
    return TextRange{LinePoint{first_row, 0}, LinePoint{last_row, last_column}};
}

}  // namespace witty
