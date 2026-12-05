// MODULE: tests/clipboard/clipboard_posix_test
// RESPONSIBILITY: Test the in-memory Linux clipboard round trip.
// DEPENDS ON: clipboard/clipboard.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "clipboard/clipboard.h"

namespace {

int test_empty_clipboard_reads_as_empty_text() {
    std::string text = "stale";
    CHECK(witty::get_clipboard_text(nullptr, text));
    CHECK(text.empty());
    return 0;
}

int test_round_trip_keeps_utf8_and_line_ends() {
    const std::string text = "witty \xC3\xA9 test\nline two";
    CHECK(witty::set_clipboard_text(nullptr, text));
    std::string read_back;
    CHECK(witty::get_clipboard_text(nullptr, read_back));
    CHECK(read_back == text);
    return 0;
}

}  // namespace

int main() {
    int failures = test_empty_clipboard_reads_as_empty_text() + test_round_trip_keeps_utf8_and_line_ends();
    return failures == 0 ? 0 : 1;
}
