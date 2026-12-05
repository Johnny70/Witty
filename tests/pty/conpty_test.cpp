// MODULE: tests/pty/conpty_test
// RESPONSIBILITY: Test Pty validation and a real round trip through cmd.exe /c echo.
// DEPENDS ON: pty/conpty.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "pty/conpty.h"

namespace {

int test_invalid_config_rejected() {
    witty::ConPty pty;
    witty::PtyConfig config;
    config.columns = 0;
    config.rows = 24;
    config.command_line = "cmd.exe";
    CHECK(!pty.start(config));
    CHECK(!pty.last_error().empty());
    config.columns = 80;
    config.command_line = "";
    CHECK(!pty.start(config));
    return 0;
}

int test_unstarted_pty_refuses_io() {
    witty::ConPty pty;
    char buffer[8];
    CHECK(pty.read(buffer, 8) == -1);
    CHECK(!pty.write("x"));
    CHECK(!pty.resize(80, 24));
    return 0;
}

int test_echo_round_trip() {
    witty::ConPty pty;
    witty::PtyConfig config;
    config.columns = 80;
    config.rows = 24;
    config.command_line = "cmd.exe /c echo witty_ok";
    CHECK(pty.start(config));

    std::string output;
    char buffer[1024];
    bool answered_cursor_query = false;
    while (output.find("witty_ok") == std::string::npos) {
        int received = pty.read(buffer, sizeof(buffer));
        CHECK(received > 0);
        output.append(buffer, static_cast<size_t>(received));
        if (!answered_cursor_query && output.find("\x1b[6n") != std::string::npos) {
            CHECK(pty.write("\x1b[1;1R"));
            answered_cursor_query = true;
        }
    }
    pty.disconnect();
    pty.close();
    return 0;
}

}  // namespace

int main() {
    int failures = test_invalid_config_rejected() + test_unstarted_pty_refuses_io() +
                   test_echo_round_trip();
    return failures == 0 ? 0 : 1;
}
