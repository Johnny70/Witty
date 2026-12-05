// MODULE: tests/pty/posix_pty_test
// RESPONSIBILITY: Test PosixPty against real child processes: validation, output, input, resize, exit, disconnect.
// DEPENDS ON: pty/posix_pty.h
// EXPOSES: main
#include <string>
#include <thread>

#include "check.h"
#include "pty/posix_pty.h"

namespace {

witty::PtyConfig shell_config(const std::string& script) {
    witty::PtyConfig config;
    config.columns = 80;
    config.rows = 24;
    config.command_line = "/bin/sh -c \"" + script + "\"";
    return config;
}

std::string read_until(witty::PosixPty& pty, const std::string& wanted) {
    std::string output;
    char buffer[1024];
    while (output.find(wanted) == std::string::npos) {
        int received = pty.read(buffer, sizeof(buffer));
        if (received <= 0) {
            break;
        }
        output.append(buffer, static_cast<std::size_t>(received));
    }
    return output;
}

int test_invalid_config_is_rejected() {
    witty::PosixPty pty;
    witty::PtyConfig config = shell_config("true");
    config.columns = 0;
    CHECK(!pty.start(config));
    CHECK(!pty.last_error().empty());
    config = shell_config("true");
    config.command_line = "sh -c true";  // not an absolute path
    CHECK(!pty.start(config));
    config.command_line = "";
    CHECK(!pty.start(config));
    return 0;
}

int test_unstarted_pty_refuses_io() {
    witty::PosixPty pty;
    char buffer[8];
    CHECK(pty.read(buffer, 8) == -1);
    CHECK(!pty.write("x"));
    CHECK(!pty.resize(80, 24));
    return 0;
}

int test_output_and_exit() {
    witty::PosixPty pty;
    CHECK(pty.start(shell_config("echo witty_ok")));
    CHECK(read_until(pty, "witty_ok").find("witty_ok") != std::string::npos);
    CHECK(pty.wait_for_process_exit(5000));
    pty.close();
    return 0;
}

int test_input_reaches_the_child() {
    witty::PosixPty pty;
    CHECK(pty.start(shell_config("read line; echo got_$line")));
    CHECK(pty.write("abc\n"));
    CHECK(read_until(pty, "got_abc").find("got_abc") != std::string::npos);
    pty.close();
    return 0;
}

int test_resize_is_seen_by_the_child() {
    witty::PosixPty pty;
    CHECK(pty.start(shell_config("read x; stty size")));
    CHECK(pty.resize(100, 30));
    CHECK(pty.write("\n"));
    CHECK(read_until(pty, "30 100").find("30 100") != std::string::npos);
    pty.close();
    return 0;
}

int test_working_directory_and_terminal_name() {
    witty::PosixPty pty;
    witty::PtyConfig config = shell_config("pwd; echo term=$TERM");
    config.working_directory = "/tmp";
    CHECK(pty.start(config));
    std::string output = read_until(pty, "term=xterm-256color");
    CHECK(output.find("/tmp") != std::string::npos);
    CHECK(output.find("term=xterm-256color") != std::string::npos);
    pty.close();
    return 0;
}

int test_disconnect_unblocks_a_reader_and_close_ends_the_child() {
    witty::PosixPty pty;
    CHECK(pty.start(shell_config("sleep 30")));
    int result = 1;
    std::thread reader([&] {
        char buffer[16];
        result = pty.read(buffer, sizeof(buffer));
    });
    pty.disconnect();
    reader.join();
    CHECK(result == 0);
    pty.close();  // must not wait 30 seconds
    return 0;
}

}  // namespace

int main() {
    int failures = test_invalid_config_is_rejected() + test_unstarted_pty_refuses_io() + test_output_and_exit() +
                   test_input_reaches_the_child() + test_resize_is_seen_by_the_child() +
                   test_working_directory_and_terminal_name() +
                   test_disconnect_unblocks_a_reader_and_close_ends_the_child();
    return failures == 0 ? 0 : 1;
}
