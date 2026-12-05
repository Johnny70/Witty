// MODULE: vt/char_width
// RESPONSIBILITY: Implementation of the character width table.
// DEPENDS ON: vt/char_width.h
// EXPOSES: see char_width.h
#include "vt/char_width.h"

#include <array>
#include <cstddef>

namespace witty {

namespace {

struct Range {
    char32_t first;
    char32_t last;
};

// Sorted, non-overlapping. Combining marks and format characters that take no cell.
constexpr std::array<Range, 14> kZeroWidth = {{
    {0x0300, 0x036F},   // combining diacritical marks
    {0x0483, 0x0489},   // Cyrillic combining
    {0x0591, 0x05BD},   // Hebrew points
    {0x0610, 0x061A},   // Arabic marks
    {0x064B, 0x065F},   // Arabic marks
    {0x1AB0, 0x1AFF},   // combining diacritical marks extended
    {0x1DC0, 0x1DFF},   // combining diacritical marks supplement
    {0x200B, 0x200F},   // zero width space, joiners, direction marks
    {0x20D0, 0x20FF},   // combining marks for symbols
    {0x2060, 0x2064},   // word joiner and invisible operators
    {0xFE00, 0xFE0F},   // variation selectors
    {0xFE20, 0xFE2F},   // combining half marks
    {0xE0100, 0xE01EF}, // variation selectors supplement
    {0x1F3FB, 0x1F3FF}, // emoji skin tone modifiers
}};

// Sorted, non-overlapping. East Asian wide and fullwidth blocks and emoji presentation characters.
constexpr std::array<Range, 36> kWide = {{
    {0x1100, 0x115F},   {0x231A, 0x231B},   {0x2329, 0x232A},   {0x23E9, 0x23EC},
    {0x23F0, 0x23F0},   {0x23F3, 0x23F3},   {0x25FD, 0x25FE},   {0x2614, 0x2615},
    {0x2648, 0x2653},   {0x267F, 0x267F},   {0x2693, 0x2693},   {0x26A1, 0x26A1},
    {0x26AA, 0x26AB},   {0x26BD, 0x26BE},   {0x26C4, 0x26C5},   {0x26D4, 0x26D4},
    {0x26EA, 0x26EA},   {0x26F2, 0x26F3},   {0x26F5, 0x26F5},   {0x26FA, 0x26FA},
    {0x26FD, 0x26FD},   {0x2705, 0x2705},   {0x270A, 0x270B},   {0x2728, 0x2728},
    {0x274C, 0x274C},   {0x2753, 0x2755},   {0x2757, 0x2757},   {0x2795, 0x2797},
    {0x2B1B, 0x2B1C},   {0x2B50, 0x2B50},   {0x2B55, 0x2B55},   {0x2E80, 0x303E},
    {0x3041, 0xA4CF},   {0xAC00, 0xD7A3},   {0xF900, 0xFAFF},   {0xFE30, 0xFE6F},
}};

constexpr std::array<Range, 9> kWideHigh = {{
    {0xFF00, 0xFF60},   {0xFFE0, 0xFFE6},   {0x1F004, 0x1F004}, {0x1F0CF, 0x1F0CF},
    {0x1F18E, 0x1F18E}, {0x1F191, 0x1F19A}, {0x1F200, 0x1F64F}, {0x1F680, 0x1F6FF},
    {0x1F900, 0x1FAFF},
}};

constexpr Range kWideCjkExtensions = {0x20000, 0x3FFFD};

template <std::size_t Count>
bool in_ranges(const std::array<Range, Count>& ranges, char32_t codepoint) {
    for (const Range& range : ranges) {
        if (codepoint >= range.first && codepoint <= range.last) {
            return true;
        }
    }
    return false;
}

}  // namespace

int char_width(char32_t codepoint) {
    if (codepoint < 0x300) {
        return 1;
    }
    if (in_ranges(kZeroWidth, codepoint)) {
        return 0;
    }
    if (in_ranges(kWide, codepoint) || in_ranges(kWideHigh, codepoint)) {
        return 2;
    }
    if (codepoint >= kWideCjkExtensions.first && codepoint <= kWideCjkExtensions.last) {
        return 2;
    }
    return 1;
}

}  // namespace witty
