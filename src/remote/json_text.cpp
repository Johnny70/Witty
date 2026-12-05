// MODULE: remote/json_text
// RESPONSIBILITY: Implementation of json_quote and json_error_reply.
// DEPENDS ON: remote/json_text.h
// EXPOSES: see json_text.h
#include "remote/json_text.h"

#include <cstdio>

namespace witty {

std::string json_quote(const std::string& text) {
    std::string quoted = "\"";
    for (char character : text) {
        unsigned char code = static_cast<unsigned char>(character);
        if (character == '"') {
            quoted += "\\\"";
        } else if (character == '\\') {
            quoted += "\\\\";
        } else if (character == '\n') {
            quoted += "\\n";
        } else if (character == '\r') {
            quoted += "\\r";
        } else if (character == '\t') {
            quoted += "\\t";
        } else if (code < 0x20) {
            char escape[8];
            std::snprintf(escape, sizeof(escape), "\\u%04x", code);
            quoted += escape;
        } else {
            quoted.push_back(character);
        }
    }
    quoted.push_back('"');
    return quoted;
}

std::string json_error_reply(const std::string& message) {
    return "{\"ok\":false,\"error\":" + json_quote(message) + "}";
}

}  // namespace witty
