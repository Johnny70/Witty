// MODULE: log/crash_handler
// RESPONSIBILITY: Log an unhandled exception (Windows) or fatal signal (Linux), with code and address, before the process ends.
// DEPENDS ON: log/log.h, Win32 SetUnhandledExceptionFilter or sigaction
// EXPOSES: format_crash_message, install_crash_handler
#pragma once

#include <cstdint>
#include <string>

namespace witty {

// Pure text such as "unhandled exception 0xc0000005 at 0x00007ff612345678". Same input, same output.
// On Linux the code is the signal number (0x0000000b = SIGSEGV) and the address the fault address.
std::string format_crash_message(std::uint32_t exception_code, std::uint64_t address);

// After this call an unhandled exception (a fatal signal on Linux) is written with log_error("crash", ...) and the
// process then ends as it would have without the handler.
void install_crash_handler();

}  // namespace witty
