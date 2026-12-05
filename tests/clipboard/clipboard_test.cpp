// MODULE: tests/clipboard/clipboard_test
// RESPONSIBILITY: Test the clipboard round trip. Uses the real system clipboard and restores
//                 the previous text afterwards.
// DEPENDS ON: clipboard/clipboard.h, window/win32_window.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "clipboard/clipboard.h"
#include "window/win32_window.h"

namespace {

int test_round_trip() {
    witty::Win32Window window;
    CHECK(window.create("clipboard test", 200, 100, witty::WindowHandlers{}));

    std::string previous;
    CHECK(witty::get_clipboard_text(window.handle(), previous));

    const std::string text = "witty \xC3\xA9 test\nline two";
    CHECK(witty::set_clipboard_text(window.handle(), text));
    std::string read_back;
    CHECK(witty::get_clipboard_text(window.handle(), read_back));
    CHECK(read_back == text);

    if (!previous.empty()) {
        CHECK(witty::set_clipboard_text(window.handle(), previous));
    }
    return 0;
}

}  // namespace

int main() { return test_round_trip() == 0 ? 0 : 1; }
