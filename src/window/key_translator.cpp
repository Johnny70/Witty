// MODULE: window/key_translator
// RESPONSIBILITY: Implementation of the virtual-key to escape-sequence table.
// DEPENDS ON: window/virtual_keys.h, window/key_translator.h
// EXPOSES: see key_translator.h
#include "window/key_translator.h"
#include "window/virtual_keys.h"

namespace witty {

namespace {

struct LetterKey {
    unsigned virtual_key;
    char final_byte;
    bool uses_ss3_when_plain;  // F1-F4 are ESC O P..S without modifiers
    bool is_cursor_key;        // arrows, Home, End: ESC O X without modifiers in application mode
};

struct TildeKey {
    unsigned virtual_key;
    int number;
};

constexpr LetterKey kLetterKeys[] = {
    {vk::UP, 'A', false, true},    {vk::DOWN, 'B', false, true}, {vk::RIGHT, 'C', false, true},
    {vk::LEFT, 'D', false, true},  {vk::HOME, 'H', false, true}, {vk::END, 'F', false, true},
    {vk::F1, 'P', true, false},    {vk::F2, 'Q', true, false},   {vk::F3, 'R', true, false},
    {vk::F4, 'S', true, false},
};

constexpr TildeKey kTildeKeys[] = {
    {vk::INSERT, 2}, {vk::DELETE_KEY, 3}, {vk::PRIOR, 5}, {vk::NEXT, 6},  {vk::F5, 15}, {vk::F6, 17},
    {vk::F7, 18},    {vk::F8, 19},    {vk::F9, 20},   {vk::F10, 21}, {vk::F11, 23}, {vk::F12, 24},
};

int modifier_code(bool ctrl_down, bool shift_down, bool alt_down) {
    return 1 + (shift_down ? 1 : 0) + (alt_down ? 2 : 0) + (ctrl_down ? 4 : 0);
}

}  // namespace

std::string translate_virtual_key(unsigned virtual_key, bool ctrl_down, bool shift_down,
                                  bool application_cursor_keys) {
    return translate_virtual_key(virtual_key, ctrl_down, shift_down, false, application_cursor_keys);
}

std::string translate_virtual_key(unsigned virtual_key, bool ctrl_down, bool shift_down, bool alt_down,
                                  bool application_cursor_keys) {
    int modifier = modifier_code(ctrl_down, shift_down, alt_down);
    for (const LetterKey& key : kLetterKeys) {
        if (key.virtual_key != virtual_key) {
            continue;
        }
        if (modifier > 1) {
            return "\x1b[1;" + std::to_string(modifier) + key.final_byte;
        }
        bool uses_ss3 = key.uses_ss3_when_plain || (key.is_cursor_key && application_cursor_keys);
        return std::string(uses_ss3 ? "\x1bO" : "\x1b[") + key.final_byte;
    }
    for (const TildeKey& key : kTildeKeys) {
        if (key.virtual_key != virtual_key) {
            continue;
        }
        std::string sequence = "\x1b[" + std::to_string(key.number);
        if (modifier > 1) {
            sequence += ";" + std::to_string(modifier);
        }
        return sequence + "~";
    }
    return "";
}

}  // namespace witty
