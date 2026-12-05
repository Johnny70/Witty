// MODULE: clipboard/clipboard_text
// RESPONSIBILITY: Convert text between terminal form (UTF-8, "\n") and clipboard form (UTF-16, CRLF).
// DEPENDS ON: text/text_encoding.h
// EXPOSES: to_clipboard_format, from_clipboard_format
#pragma once

#include <string>

namespace witty {

// Every "\n" or "\r\n" or lone "\r" becomes "\r\n". Invalid UTF-8 gives an empty result.
std::wstring to_clipboard_format(const std::string& terminal_text);

// "\r\n" and lone "\r" become "\n". Invalid UTF-16 gives an empty result.
std::string from_clipboard_format(const std::wstring& clipboard_text);

}  // namespace witty
