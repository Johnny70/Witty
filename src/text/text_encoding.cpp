// MODULE: text/text_encoding
// RESPONSIBILITY: Portable text encoding conversions. std::wstring holds UTF-16 code units on every platform.
// DEPENDS ON: text/text_encoding.h, log/log.h
// EXPOSES: see text_encoding.h
#include "text/text_encoding.h"

#include <cstddef>
#include <cstdint>

#include "log/log.h"

namespace witty {

namespace {

bool is_high_surrogate(std::uint32_t unit) { return unit >= 0xD800 && unit <= 0xDBFF; }
bool is_low_surrogate(std::uint32_t unit) { return unit >= 0xDC00 && unit <= 0xDFFF; }

void append_utf8(std::string& output, std::uint32_t codepoint) {
    if (codepoint <= 0x7F) {
        output.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        output.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        output.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        output.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
}

// Reads one codepoint at `position` and advances it. Returns false for malformed, overlong,
// surrogate or too-large sequences.
bool read_utf8(const std::string& text, std::size_t& position, std::uint32_t& codepoint) {
    unsigned char lead = static_cast<unsigned char>(text[position]);
    std::size_t length = 0;
    std::uint32_t minimum = 0;
    if (lead < 0x80) {
        codepoint = lead;
        position += 1;
        return true;
    } else if (lead >= 0xC2 && lead <= 0xDF) {
        length = 2;
        codepoint = lead & 0x1F;
        minimum = 0x80;
    } else if (lead >= 0xE0 && lead <= 0xEF) {
        length = 3;
        codepoint = lead & 0x0F;
        minimum = 0x800;
    } else if (lead >= 0xF0 && lead <= 0xF4) {
        length = 4;
        codepoint = lead & 0x07;
        minimum = 0x10000;
    } else {
        return false;
    }
    if (position + length > text.size()) {
        return false;
    }
    for (std::size_t index = 1; index < length; ++index) {
        unsigned char continuation = static_cast<unsigned char>(text[position + index]);
        if ((continuation & 0xC0) != 0x80) {
            return false;
        }
        codepoint = (codepoint << 6) | (continuation & 0x3F);
    }
    if (codepoint < minimum || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        return false;
    }
    position += length;
    return true;
}

}  // namespace

std::string utf8_from_utf16(const std::wstring& text) {
    std::string result;
    std::size_t position = 0;
    while (position < text.size()) {
        std::uint32_t unit = static_cast<std::uint32_t>(text[position]) & 0xFFFF;
        position += 1;
        if (is_low_surrogate(unit)) {
            log_error("text_encoding", "invalid UTF-16 input (unpaired low surrogate)");
            return "";
        }
        if (is_high_surrogate(unit)) {
            bool has_low = position < text.size() &&
                           is_low_surrogate(static_cast<std::uint32_t>(text[position]) & 0xFFFF);
            if (!has_low) {
                log_error("text_encoding", "invalid UTF-16 input (unpaired high surrogate)");
                return "";
            }
            std::uint32_t low = static_cast<std::uint32_t>(text[position]) & 0xFFFF;
            position += 1;
            unit = 0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00);
        }
        append_utf8(result, unit);
    }
    return result;
}

std::wstring utf16_from_utf8(const std::string& text) {
    std::wstring result;
    std::size_t position = 0;
    while (position < text.size()) {
        std::uint32_t codepoint = 0;
        if (!read_utf8(text, position, codepoint)) {
            log_error("text_encoding", "invalid UTF-8 input at byte " + std::to_string(position));
            return L"";
        }
        result += utf16_from_codepoint(static_cast<char32_t>(codepoint));
    }
    return result;
}

std::wstring utf16_from_codepoint(char32_t codepoint) {
    bool is_surrogate = codepoint >= 0xD800 && codepoint <= 0xDFFF;
    if (is_surrogate || codepoint > 0x10FFFF) {
        return std::wstring(1, static_cast<wchar_t>(0xFFFD));
    }
    if (codepoint <= 0xFFFF) {
        return std::wstring(1, static_cast<wchar_t>(codepoint));
    }
    char32_t offset = codepoint - 0x10000;
    std::wstring pair;
    pair.push_back(static_cast<wchar_t>(0xD800 + (offset >> 10)));
    pair.push_back(static_cast<wchar_t>(0xDC00 + (offset & 0x3FF)));
    return pair;
}

}  // namespace witty
