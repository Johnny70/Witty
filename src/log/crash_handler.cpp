// MODULE: log/crash_handler
// RESPONSIBILITY: The text of a crash log line, the same on every platform.
// DEPENDS ON: log/crash_handler.h
// EXPOSES: see crash_handler.h (format_crash_message)
#include "log/crash_handler.h"

#include <cstdio>

namespace witty {

std::string format_crash_message(std::uint32_t exception_code, std::uint64_t address) {
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), "unhandled exception 0x%08x at 0x%016llx", exception_code,
                  static_cast<unsigned long long>(address));
    return buffer;
}

}  // namespace witty
