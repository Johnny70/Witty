// MODULE: tests/log/crash_handler_test
// RESPONSIBILITY: Test the crash message text.
// DEPENDS ON: log/crash_handler.h
// EXPOSES: main
#include "check.h"
#include "log/crash_handler.h"

namespace {

int test_message_has_code_and_address() {
    CHECK(witty::format_crash_message(0xc0000005u, 0x7ff612345678ull) ==
          "unhandled exception 0xc0000005 at 0x00007ff612345678");
    return 0;
}

}  // namespace

int main() {
    return test_message_has_code_and_address() == 0 ? 0 : 1;
}
