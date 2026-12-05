// MODULE: window/control_keys
// RESPONSIBILITY: Implementation of translate_control_key.
// DEPENDS ON: window/control_keys.h, window/virtual_keys.h
// EXPOSES: see control_keys.h
#include "window/control_keys.h"

#include "window/virtual_keys.h"

namespace witty {

namespace {

constexpr char kEscape = '\x1b';
constexpr char kDelete = '\x7f';
constexpr char kLetterOffset = 'A' - 1;  // Ctrl+A is 0x01

std::string plain_key_bytes(unsigned virtual_key, bool shift_down) {
    switch (virtual_key) {
        case vk::RETURN: return "\r";
        case vk::BACK: return std::string(1, kDelete);
        case vk::TAB: return shift_down ? "\x1b[Z" : "\t";
        case vk::ESCAPE: return std::string(1, kEscape);
        default: return "";
    }
}

std::string ctrl_key_bytes(unsigned virtual_key) {
    if (virtual_key >= 'A' && virtual_key <= 'Z') {
        return std::string(1, static_cast<char>(virtual_key - kLetterOffset));
    }
    switch (virtual_key) {
        case vk::SPACE: return std::string(1, '\0');
        case vk::OEM_OPEN_BRACKET: return std::string(1, kEscape);
        case vk::OEM_CLOSE_BRACKET: return std::string(1, '\x1d');
        default: return "";
    }
}

}  // namespace

std::string translate_control_key(unsigned virtual_key, bool ctrl_down, bool shift_down, bool alt_down) {
    std::string bytes = ctrl_down ? ctrl_key_bytes(virtual_key) : plain_key_bytes(virtual_key, shift_down);
    if (bytes.empty()) {
        return "";
    }
    return alt_down ? std::string(1, kEscape) + bytes : bytes;
}

}  // namespace witty
