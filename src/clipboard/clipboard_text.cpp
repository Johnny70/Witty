// MODULE: clipboard/clipboard_text
// RESPONSIBILITY: Implementation of clipboard text conversion.
// DEPENDS ON: clipboard/clipboard_text.h
// EXPOSES: see clipboard_text.h
#include "clipboard/clipboard_text.h"

#include "text/text_encoding.h"

namespace witty {

std::wstring to_clipboard_format(const std::string& terminal_text) {
    std::wstring wide = utf16_from_utf8(terminal_text);
    std::wstring result;
    for (size_t index = 0; index < wide.size(); ++index) {
        wchar_t character = wide[index];
        if (character == L'\r') {
            bool is_crlf = index + 1 < wide.size() && wide[index + 1] == L'\n';
            index += is_crlf ? 1 : 0;
            result += L"\r\n";
        } else if (character == L'\n') {
            result += L"\r\n";
        } else {
            result.push_back(character);
        }
    }
    return result;
}

std::string from_clipboard_format(const std::wstring& clipboard_text) {
    std::wstring normalized;
    for (size_t index = 0; index < clipboard_text.size(); ++index) {
        wchar_t character = clipboard_text[index];
        if (character == L'\r') {
            bool is_crlf = index + 1 < clipboard_text.size() && clipboard_text[index + 1] == L'\n';
            index += is_crlf ? 1 : 0;
            normalized.push_back(L'\n');
        } else {
            normalized.push_back(character);
        }
    }
    return utf8_from_utf16(normalized);
}

}  // namespace witty
