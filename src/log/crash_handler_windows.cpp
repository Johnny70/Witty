// MODULE: log/crash_handler_windows
// RESPONSIBILITY: install_crash_handler for Windows: log an unhandled exception, then let it end the process.
// DEPENDS ON: log/crash_handler.h, log/log.h, Win32 SetUnhandledExceptionFilter
// EXPOSES: see crash_handler.h (install_crash_handler)
#include <windows.h>

#include "log/crash_handler.h"
#include "log/log.h"

namespace witty {

namespace {

LONG WINAPI log_unhandled_exception(EXCEPTION_POINTERS* pointers) {
    std::uint32_t code = static_cast<std::uint32_t>(pointers->ExceptionRecord->ExceptionCode);
    std::uint64_t address = reinterpret_cast<std::uint64_t>(pointers->ExceptionRecord->ExceptionAddress);
    log_error("crash", format_crash_message(code, address));
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

void install_crash_handler() {
    SetUnhandledExceptionFilter(log_unhandled_exception);
}

}  // namespace witty
