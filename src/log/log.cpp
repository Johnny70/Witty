// MODULE: log/log
// RESPONSIBILITY: Implementation of JSON log line formatting and output.
// DEPENDS ON: log/log.h, Win32 OutputDebugString (Windows builds only)
// EXPOSES: see log.h
#include "log/log.h"

#include <cstdio>

#ifdef _WIN32
#include <windows.h>
#endif

namespace witty {

namespace {

std::string escape_json(const std::string& text) {
    std::string escaped;
    for (unsigned char character : text) {
        if (character == '"') {
            escaped += "\\\"";
        } else if (character == '\\') {
            escaped += "\\\\";
        } else if (character == '\n') {
            escaped += "\\n";
        } else if (character == '\r') {
            escaped += "\\r";
        } else if (character == '\t') {
            escaped += "\\t";
        } else if (character < 0x20) {
            char buffer[8];
            std::snprintf(buffer, sizeof(buffer), "\\u%04x", character);
            escaped += buffer;
        } else {
            escaped += static_cast<char>(character);
        }
    }
    return escaped;
}

void write_line(const std::string& line) {
    std::fprintf(stderr, "%s\n", line.c_str());
#ifdef _WIN32
    OutputDebugStringA((line + "\n").c_str());
#endif
}

}  // namespace

std::string format_log_line(const std::string& level, const std::string& component,
                            const std::string& message) {
    return "{\"level\":\"" + escape_json(level) + "\",\"component\":\"" +
           escape_json(component) + "\",\"message\":\"" + escape_json(message) + "\"}";
}

void log_error(const std::string& component, const std::string& message) {
    write_line(format_log_line("error", component, message));
}

void log_info(const std::string& component, const std::string& message) {
    write_line(format_log_line("info", component, message));
}

}  // namespace witty
