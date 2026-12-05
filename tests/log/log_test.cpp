// MODULE: tests/log/log_test
// RESPONSIBILITY: Test JSON log line formatting.
// DEPENDS ON: log/log.h
// EXPOSES: main
#include "check.h"
#include "log/log.h"

namespace {

int test_plain_line() {
    CHECK(witty::format_log_line("error", "pty", "boom") ==
          "{\"level\":\"error\",\"component\":\"pty\",\"message\":\"boom\"}");
    return 0;
}

int test_escaping() {
    std::string line = witty::format_log_line("info", "x", "a\"b\\c\nd");
    CHECK(line.find("a\\\"b\\\\c\\nd") != std::string::npos);
    return 0;
}

int test_control_character_escaped() {
    std::string line = witty::format_log_line("info", "x", std::string(1, '\x01'));
    CHECK(line.find("\\u0001") != std::string::npos);
    return 0;
}

}  // namespace

int main() {
    int failures = test_plain_line() + test_escaping() + test_control_character_escaped();
    return failures == 0 ? 0 : 1;
}
