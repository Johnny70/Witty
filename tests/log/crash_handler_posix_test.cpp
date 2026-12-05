// MODULE: tests/log/crash_handler_posix_test
// RESPONSIBILITY: Test that a fatal signal is logged as a crash line and still ends the process with that signal (in a child process).
// DEPENDS ON: log/crash_handler.h
// EXPOSES: main
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "check.h"
#include "log/crash_handler.h"

namespace {

int test_fatal_signal_is_logged_and_still_kills_the_process() {
    std::filesystem::path log_file = std::filesystem::temp_directory_path() / ("witty-crash-test-" + std::to_string(getpid()));
    pid_t child = fork();
    CHECK(child >= 0);
    if (child == 0) {
        if (std::freopen(log_file.c_str(), "w", stderr) == nullptr) {
            _exit(90);
        }
        std::setvbuf(stderr, nullptr, _IONBF, 0);  // stderr is unbuffered in a normal process; freopen resets that
        witty::install_crash_handler();
        raise(SIGSEGV);
        _exit(91);  // not reached: the handler raises the signal again
    }
    int status = 0;
    CHECK(waitpid(child, &status, 0) == child);
    CHECK(WIFSIGNALED(status));
    CHECK(WTERMSIG(status) == SIGSEGV);
    std::ifstream file(log_file);
    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    std::filesystem::remove(log_file);
    CHECK(text.find("\"component\":\"crash\"") != std::string::npos);
    CHECK(text.find("unhandled exception 0x0000000b") != std::string::npos);
    return 0;
}

}  // namespace

int main() {
    return test_fatal_signal_is_logged_and_still_kills_the_process() == 0 ? 0 : 1;
}
