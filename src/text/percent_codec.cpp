// MODULE: text/percent_codec
// RESPONSIBILITY: Implementation of percent_encode and percent_decode.
// DEPENDS ON: text/percent_codec.h
// EXPOSES: see percent_codec.h
#include "text/percent_codec.h"

namespace witty {

namespace {

const char kHexDigits[] = "0123456789ABCDEF";

bool is_plain(unsigned char byte) {
    bool letter = (byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z');
    bool digit = byte >= '0' && byte <= '9';
    return letter || digit || byte == '.' || byte == '_' || byte == '~' || byte == '/' || byte == ':' || byte == '-';
}

int hex_value(char character) {
    if (character >= '0' && character <= '9') {
        return character - '0';
    }
    if (character >= 'a' && character <= 'f') {
        return character - 'a' + 10;
    }
    if (character >= 'A' && character <= 'F') {
        return character - 'A' + 10;
    }
    return -1;
}

}  // namespace

std::string percent_encode(const std::string& text) {
    std::string encoded;
    for (char character : text) {
        unsigned char byte = static_cast<unsigned char>(character);
        if (is_plain(byte)) {
            encoded += character;
        } else {
            encoded += '%';
            encoded += kHexDigits[byte >> 4];
            encoded += kHexDigits[byte & 15];
        }
    }
    return encoded;
}

bool percent_decode(const std::string& encoded, std::string& decoded) {
    decoded.clear();
    for (size_t index = 0; index < encoded.size(); ++index) {
        char character = encoded[index];
        if (character == '%') {
            bool complete = index + 2 < encoded.size();
            int high = complete ? hex_value(encoded[index + 1]) : -1;
            int low = complete ? hex_value(encoded[index + 2]) : -1;
            if (high < 0 || low < 0) {
                decoded.clear();
                return false;
            }
            character = static_cast<char>(high * 16 + low);
            index += 2;
        }
        unsigned char byte = static_cast<unsigned char>(character);
        if (byte < 0x20 || byte == 0x7F) {
            decoded.clear();
            return false;
        }
        decoded += character;
    }
    return true;
}

}  // namespace witty
