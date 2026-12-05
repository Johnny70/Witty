// MODULE: window/key_binding
// RESPONSIBILITY: Implementation of parse_key_binding.
// DEPENDS ON: window/virtual_keys.h, window/key_binding.h, window/key_binding_commands.h
// EXPOSES: see key_binding.h
#include "window/key_binding.h"

#include <cctype>
#include <string_view>
#include <utility>
#include <vector>

#include "window/key_binding_commands.h"
#include "window/virtual_keys.h"

namespace witty {

namespace {

constexpr std::pair<std::string_view, unsigned> kNamedKeys[] = {
    {"tab", vk::TAB},          {"insert", vk::INSERT},   {"pageup", vk::PRIOR},
    {"pagedown", vk::NEXT},    {"left", vk::LEFT},       {"right", vk::RIGHT},
    {"up", vk::UP},            {"down", vk::DOWN},       {"comma", vk::OEM_COMMA},
    {"period", vk::OEM_PERIOD}, {"open_bracket", vk::OEM_OPEN_BRACKET}, {"close_bracket", vk::OEM_CLOSE_BRACKET},
};

std::vector<std::string> split(const std::string& text, char separator) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t end = text.find(separator, start);
        parts.push_back(text.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) {
            return parts;
        }
        start = end + 1;
    }
}

// Returns the virtual key of a key name, or 0 when the name is unknown.
unsigned virtual_key_of(const std::string& name) {
    if (name.size() == 1 && std::isalpha(static_cast<unsigned char>(name[0])) != 0) {
        return static_cast<unsigned>(std::toupper(static_cast<unsigned char>(name[0])));
    }
    if (name.size() == 1 && std::isdigit(static_cast<unsigned char>(name[0])) != 0) {
        return static_cast<unsigned>(name[0]);
    }
    if (name.size() >= 2 && name.size() <= 3 && name[0] == 'f') {
        int number = 0;
        for (size_t index = 1; index < name.size(); ++index) {
            if (std::isdigit(static_cast<unsigned char>(name[index])) == 0) {
                return 0;
            }
            number = number * 10 + (name[index] - '0');
        }
        bool leading_zero = name[1] == '0';
        return (number >= 1 && number <= 12 && !leading_zero) ? vk::F1 + static_cast<unsigned>(number - 1) : 0;
    }
    for (const auto& entry : kNamedKeys) {
        if (entry.first == name) {
            return entry.second;
        }
    }
    return 0;
}

}  // namespace

std::string parse_key_binding(const std::string& value, KeyBinding& binding) {
    size_t gap = value.find_first_of(" \t");
    if (gap == std::string::npos) {
        return "map needs keys and a command, like: map ctrl+shift+t new_tab";
    }
    std::string keys = value.substr(0, gap);
    size_t command_start = value.find_first_not_of(" \t", gap);
    std::string command_name = value.substr(command_start);
    if (command_name.find_first_of(" \t") != std::string::npos) {
        return "map takes exactly one command name";
    }
    KeyBinding parsed;
    std::vector<std::string> parts = split(keys, '+');
    unsigned key = virtual_key_of(parts.back());
    if (key == 0) {
        return "unknown key: " + parts.back();
    }
    parsed.virtual_key = key;
    for (size_t index = 0; index + 1 < parts.size(); ++index) {
        if (parts[index] == "ctrl") {
            parsed.ctrl = true;
        } else if (parts[index] == "shift") {
            parsed.shift = true;
        } else {
            return "unknown modifier (use ctrl or shift): " + parts[index];
        }
    }
    if (!parsed.ctrl && !parsed.shift) {
        return "the shortcut needs ctrl or shift";
    }
    if (command_name != "none") {
        for (const auto& entry : kCommandNames) {
            if (entry.first == command_name) {
                parsed.command = entry.second;
            }
        }
        if (!parsed.command.has_value()) {
            return "unknown command: " + command_name;
        }
    }
    binding = parsed;
    return "";
}

}  // namespace witty
