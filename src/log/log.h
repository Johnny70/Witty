// MODULE: log/log
// RESPONSIBILITY: Write machine-readable JSON log lines (one object per line).
// DEPENDS ON: standard library
// EXPOSES: format_log_line, log_error, log_info
#pragma once

#include <string>

namespace witty {

// Returns one JSON object: {"level":..,"component":..,"message":..}. Pure, no timestamp.
std::string format_log_line(const std::string& level, const std::string& component,
                            const std::string& message);

// Writes the formatted line to stderr (and to the debugger output on Windows).
void log_error(const std::string& component, const std::string& message);
void log_info(const std::string& component, const std::string& message);

}  // namespace witty
