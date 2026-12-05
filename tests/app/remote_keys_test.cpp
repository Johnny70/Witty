// MODULE: tests/app/remote_keys_test
// RESPONSIBILITY: Test the key names of the remote send-key command.
// DEPENDS ON: window/virtual_keys.h, app/remote_keys.h
// EXPOSES: main
#include <string>

#include "app/remote_keys.h"
#include "check.h"
#include "window/virtual_keys.h"

namespace {

std::string bytes_of(const std::string& keys, bool application_cursor_keys = false) {
    std::string bytes;
    std::string error;
    return witty::keys_to_bytes(keys, application_cursor_keys, bytes, error) ? bytes : "<error: " + error + ">";
}

int test_named_and_plain_keys() {
    CHECK(bytes_of("enter") == "\r");
    CHECK(bytes_of("tab esc backspace space") == "\t\x1b\x7f ");
    CHECK(bytes_of("a b") == "ab");
    CHECK(bytes_of("up") == "\x1b[A");
    CHECK(bytes_of("up", true) == "\x1bOA");
    CHECK(bytes_of("f5") == "\x1b[15~");
    return 0;
}

int test_modifiers() {
    CHECK(bytes_of("ctrl+c") == "\x03");
    CHECK(bytes_of("ctrl+[") == "\x1b");
    CHECK(bytes_of("alt+x") == "\x1bx");
    CHECK(bytes_of("shift+tab") == "\x1b[Z");
    CHECK(bytes_of("ctrl+left") == "\x1b[1;5D");
    CHECK(bytes_of("alt+enter") == "\x1b\r");
    return 0;
}

int test_unknown_keys_are_errors() {
    CHECK(bytes_of("hyper").find("<error: unknown key: hyper>") == 0);
    CHECK(bytes_of("ctrl+1").find("<error") == 0);
    CHECK(bytes_of("  ").find("<error: no keys given>") == 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_named_and_plain_keys() + test_modifiers() + test_unknown_keys_are_errors();
    return failures == 0 ? 0 : 1;
}
