// MODULE: remote/text_escapes
// RESPONSIBILITY: Implementation of decode_text_escapes.
// DEPENDS ON: remote/text_escapes.h
// EXPOSES: see text_escapes.h
#include "remote/text_escapes.h"

namespace witty {

namespace {

int hex_value(char digit) {
    if (digit >= '0' && digit <= '9') return digit - '0';
    if (digit >= 'a' && digit <= 'f') return digit - 'a' + 10;
    if (digit >= 'A' && digit <= 'F') return digit - 'A' + 10;
    return -1;
}

}  // namespace

bool decode_text_escapes(const std::string& encoded, std::string& decoded, std::string& error) {
    decoded.clear();
    for (size_t index = 0; index < encoded.size(); ++index) {
        if (encoded[index] != '\\') {
            decoded.push_back(encoded[index]);
            continue;
        }
        if (index + 1 >= encoded.size()) {
            error = "text ends with a lone backslash";
            return false;
        }
        char kind = encoded[++index];
        if (kind == 'n') {
            decoded.push_back('\n');
        } else if (kind == 'r') {
            decoded.push_back('\r');
        } else if (kind == 't') {
            decoded.push_back('\t');
        } else if (kind == 'e') {
            decoded.push_back('\x1b');
        } else if (kind == '\\') {
            decoded.push_back('\\');
        } else if (kind == 'x' && index + 2 < encoded.size() && hex_value(encoded[index + 1]) >= 0 &&
                   hex_value(encoded[index + 2]) >= 0) {
            decoded.push_back(
                static_cast<char>(hex_value(encoded[index + 1]) * 16 + hex_value(encoded[index + 2])));
            index += 2;
        } else {
            error = "unknown escape in text";
            return false;
        }
    }
    return true;
}

}  // namespace witty
