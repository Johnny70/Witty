// MODULE: app/remote_keys
// RESPONSIBILITY: Implementation of keys_to_bytes.
// DEPENDS ON: window/virtual_keys.h, app/remote_keys.h, window/key_translator.h
// EXPOSES: see remote_keys.h
#include "app/remote_keys.h"

#include <sstream>
#include <vector>

#include "window/key_translator.h"
#include "window/virtual_keys.h"

namespace witty {

namespace {

struct NamedKey {
    const char* name;
    unsigned virtual_key;
};

constexpr NamedKey kNamedKeys[] = {
    {"up", vk::UP},       {"down", vk::DOWN},     {"left", vk::LEFT}, {"right", vk::RIGHT}, {"home", vk::HOME},
    {"end", vk::END},     {"pageup", vk::PRIOR},  {"pagedown", vk::NEXT}, {"insert", vk::INSERT},
    {"delete", vk::DELETE_KEY}, {"f1", vk::F1},       {"f2", vk::F2},     {"f3", vk::F3},       {"f4", vk::F4},
    {"f5", vk::F5},       {"f6", vk::F6},         {"f7", vk::F7},     {"f8", vk::F8},       {"f9", vk::F9},
    {"f10", vk::F10},     {"f11", vk::F11},       {"f12", vk::F12},
};

struct KeySpec {
    bool ctrl = false;
    bool alt = false;
    bool shift = false;
    std::string name;
};

KeySpec split_modifiers(const std::string& key) {
    KeySpec spec;
    spec.name = key;
    bool found = true;
    while (found && spec.name.size() > 1) {
        found = false;
        for (const char* prefix : {"ctrl+", "alt+", "shift+"}) {
            std::string modifier = prefix;
            if (spec.name.compare(0, modifier.size(), modifier) == 0 && spec.name.size() > modifier.size()) {
                spec.ctrl = spec.ctrl || modifier == "ctrl+";
                spec.alt = spec.alt || modifier == "alt+";
                spec.shift = spec.shift || modifier == "shift+";
                spec.name = spec.name.substr(modifier.size());
                found = true;
            }
        }
    }
    return spec;
}

bool control_byte(char character, char& byte) {
    if (character >= 'a' && character <= 'z') {
        byte = static_cast<char>(character - 'a' + 1);
    } else if (character >= 'A' && character <= 'Z') {
        byte = static_cast<char>(character - 'A' + 1);
    } else if (character >= '[' && character <= '_') {
        byte = static_cast<char>(character - '@');
    } else if (character == ' ' || character == '@') {
        byte = 0;
    } else {
        return false;
    }
    return true;
}

bool base_bytes(const KeySpec& spec, bool application_cursor_keys, std::string& bytes) {
    if (spec.name == "enter") {
        bytes = "\r";
    } else if (spec.name == "tab") {
        bytes = spec.shift ? "\x1b[Z" : "\t";
    } else if (spec.name == "esc") {
        bytes = "\x1b";
    } else if (spec.name == "backspace") {
        bytes = "\x7f";
    } else if (spec.name == "space") {
        bytes = spec.ctrl ? std::string(1, '\0') : " ";
    } else if (spec.name.size() == 1 && spec.name[0] >= ' ' && spec.name[0] < 0x7f) {
        char byte = spec.name[0];
        bytes = spec.ctrl ? (control_byte(byte, byte) ? std::string(1, byte) : std::string()) : spec.name;
    } else {
        for (const NamedKey& key : kNamedKeys) {
            if (spec.name == key.name) {
                bytes = translate_virtual_key(key.virtual_key, spec.ctrl, spec.shift, application_cursor_keys);
            }
        }
    }
    return !bytes.empty();
}

}  // namespace

bool keys_to_bytes(const std::string& keys, bool application_cursor_keys, std::string& bytes, std::string& error) {
    bytes.clear();
    std::istringstream words(keys);
    std::string word;
    while (words >> word) {
        KeySpec spec = split_modifiers(word);
        std::string key_bytes;
        if (!base_bytes(spec, application_cursor_keys, key_bytes)) {
            error = "unknown key: " + word.substr(0, 40);
            return false;
        }
        bytes += spec.alt ? "\x1b" + key_bytes : key_bytes;
    }
    if (bytes.empty()) {
        error = "no keys given";
        return false;
    }
    return true;
}

}  // namespace witty
