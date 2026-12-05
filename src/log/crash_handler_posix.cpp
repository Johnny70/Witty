// MODULE: log/crash_handler_posix
// RESPONSIBILITY: install_crash_handler for Linux: log a fatal signal (number and fault address), then end the process with that same signal.
// DEPENDS ON: log/crash_handler.h, log/log.h, sigaction
// EXPOSES: see crash_handler.h (install_crash_handler)
#include <signal.h>

#include <cstdint>
#include <cstdlib>

#include "log/crash_handler.h"
#include "log/log.h"

namespace witty {

namespace {

constexpr int kFatalSignals[] = {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT};
constexpr size_t kAlternateStackBytes = 64 * 1024;  // lets the handler run after a stack overflow

// The process is already going down, so this is best effort: the default action is restored first,
// so a fault inside the handler cannot loop, and the signal is raised again at the end.
void log_fatal_signal(int signal_number, siginfo_t* info, void*) {
    signal(signal_number, SIG_DFL);
    std::uint64_t address = reinterpret_cast<std::uint64_t>(info->si_addr);
    log_error("crash", format_crash_message(static_cast<std::uint32_t>(signal_number), address));
    raise(signal_number);
}

}  // namespace

void install_crash_handler() {
    static char alternate_stack[kAlternateStackBytes];
    stack_t stack = {};
    stack.ss_sp = alternate_stack;
    stack.ss_size = sizeof(alternate_stack);
    if (sigaltstack(&stack, nullptr) != 0) {
        log_error("crash", "sigaltstack failed, a stack overflow will not be logged");
    }
    for (int signal_number : kFatalSignals) {
        struct sigaction action = {};
        action.sa_sigaction = log_fatal_signal;
        action.sa_flags = SA_SIGINFO | SA_ONSTACK;
        sigemptyset(&action.sa_mask);
        if (sigaction(signal_number, &action, nullptr) != 0) {
            log_error("crash", "cannot install the handler for signal " + std::to_string(signal_number));
        }
    }
}

}  // namespace witty
