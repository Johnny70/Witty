// MODULE: window/alt_meta
// RESPONSIBILITY: Implementation of encode_alt_character and is_alt_gr.
// DEPENDS ON: window/alt_meta.h
// EXPOSES: see alt_meta.h
#include "window/alt_meta.h"

#include "text/text_encoding.h"

namespace witty {

namespace {

constexpr wchar_t kFirstPrintable = 0x21;  // the character after the space
constexpr wchar_t kDelete = 0x7f;
constexpr wchar_t kFirstHighSurrogate = 0xD800;
constexpr wchar_t kLastLowSurrogate = 0xDFFF;

}  // namespace

std::string encode_alt_character(wchar_t character) {
    bool is_surrogate = character >= kFirstHighSurrogate && character <= kLastLowSurrogate;
    if (character < kFirstPrintable || character == kDelete || is_surrogate) {
        return "";
    }
    return "\x1b" + utf8_from_utf16(std::wstring(1, character));
}

bool is_alt_gr(bool ctrl_down, bool alt_down) { return ctrl_down && alt_down; }

}  // namespace witty
