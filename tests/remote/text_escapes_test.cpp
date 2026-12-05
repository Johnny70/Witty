// MODULE: tests/remote/text_escapes_test
// RESPONSIBILITY: Test the backslash escapes of remote control text arguments.
// DEPENDS ON: remote/text_escapes.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "remote/text_escapes.h"

namespace {

int test_known_escapes_decode() {
    std::string decoded;
    std::string error;
    CHECK(witty::decode_text_escapes("a\\n\\r\\t\\e\\\\\\x41", decoded, error));
    CHECK(decoded == "a\n\r\t\x1b\\A");
    return 0;
}

int test_bad_escapes_fail_with_a_message() {
    std::string decoded;
    std::string error;
    CHECK(!witty::decode_text_escapes("x\\", decoded, error) && !error.empty());
    error.clear();
    CHECK(!witty::decode_text_escapes("\\q", decoded, error) && !error.empty());
    error.clear();
    CHECK(!witty::decode_text_escapes("\\x4", decoded, error) && !error.empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_known_escapes_decode() + test_bad_escapes_fail_with_a_message();
    return failures == 0 ? 0 : 1;
}
