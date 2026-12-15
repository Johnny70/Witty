// MODULE: render/tab_label_text
// RESPONSIBILITY: Turn the UTF-16 text of a tab label into characters, and the constants of the tab bar both software painters share.
// DEPENDS ON: standard library
// EXPOSES: codepoints_of, kTabInsetPixels, kTabGapPixels, kCloseMark
#pragma once

#include <string>

namespace witty {

constexpr float kTabInsetPixels = 4.0f;
constexpr float kTabGapPixels = 1.0f;
constexpr char32_t kCloseMark = U'\u00D7';

// The wstring holds UTF-16 code units on every platform; a surrogate pair is one character.
inline std::u32string codepoints_of(const std::wstring& text) {
    std::u32string result;
    for (std::size_t index = 0; index < text.size(); ++index) {
        char32_t unit = static_cast<char32_t>(text[index]) & 0xFFFF;
        bool high = unit >= 0xD800 && unit < 0xDC00;
        bool has_low = index + 1 < text.size() && ((static_cast<char32_t>(text[index + 1]) & 0xFFFF) >= 0xDC00) &&
                       ((static_cast<char32_t>(text[index + 1]) & 0xFFFF) < 0xE000);
        if (high && has_low) {
            char32_t low = static_cast<char32_t>(text[index + 1]) & 0xFFFF;
            result.push_back(0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00));
            ++index;
        } else {
            result.push_back(unit);
        }
    }
    return result;
}

}  // namespace witty
