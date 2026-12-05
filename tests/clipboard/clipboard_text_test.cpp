// MODULE: tests/clipboard/clipboard_text_test
// RESPONSIBILITY: Test conversion between terminal text and clipboard text.
// DEPENDS ON: clipboard/clipboard_text.h
// EXPOSES: main
#include "check.h"
#include "clipboard/clipboard_text.h"

namespace {

int test_to_clipboard_uses_crlf() {
    CHECK(witty::to_clipboard_format("a\nb") == L"a\r\nb");
    CHECK(witty::to_clipboard_format("a\r\nb") == L"a\r\nb");
    CHECK(witty::to_clipboard_format("a\rb") == L"a\r\nb");
    CHECK(witty::to_clipboard_format("\xC3\xA9") == L"é");
    return 0;
}

int test_from_clipboard_uses_lf() {
    CHECK(witty::from_clipboard_format(L"a\r\nb\r") == "a\nb\n");
    CHECK(witty::from_clipboard_format(L"€") == "\xE2\x82\xAC");
    return 0;
}

int test_invalid_input_gives_empty_result() {
    CHECK(witty::to_clipboard_format("\xFF\xFE").empty());
    CHECK(witty::from_clipboard_format(std::wstring(1, static_cast<wchar_t>(0xD800))).empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_to_clipboard_uses_crlf() + test_from_clipboard_uses_lf() +
                   test_invalid_input_gives_empty_result();
    return failures == 0 ? 0 : 1;
}
