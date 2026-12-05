// MODULE: vt/graphics/graphics_command
// RESPONSIBILITY: Implementation of parse_graphics_command.
// DEPENDS ON: vt/graphics/graphics_command.h
// EXPOSES: see graphics_command.h
#include "vt/graphics/graphics_command.h"

#include <cstdlib>

namespace witty {

namespace {

constexpr long kMaxNumber = 1000000000;

bool parse_number(const std::string& text, int& value) {
    if (text.empty() || text.size() > 11) {
        return false;
    }
    size_t start = text[0] == '-' ? 1 : 0;
    if (start == text.size()) {
        return false;
    }
    for (size_t index = start; index < text.size(); ++index) {
        if (text[index] < '0' || text[index] > '9') {
            return false;
        }
    }
    long number = std::strtol(text.c_str(), nullptr, 10);
    if (number > kMaxNumber || number < -kMaxNumber) {
        return false;
    }
    value = static_cast<int>(number);
    return true;
}

bool apply_number(char key, int number, GraphicsCommand& command) {
    switch (key) {
        case 'f': command.format = number; return true;
        case 'i': command.image_id = number; return true;
        case 'I': command.image_number = number; return true;
        case 'p': command.placement_id = number; return true;
        case 's': command.width = number; return true;
        case 'v': command.height = number; return true;
        case 'm': command.more_chunks = number; return true;
        case 'c': command.columns = number; return true;
        case 'r': command.rows = number; return true;
        case 'x': command.source_x = number; return true;
        case 'y': command.source_y = number; return true;
        case 'w': command.source_width = number; return true;
        case 'h': command.source_height = number; return true;
        case 'X': command.cell_offset_x = number; return true;
        case 'Y': command.cell_offset_y = number; return true;
        case 'z': command.z_index = number; return true;
        case 'C': command.cursor_policy = number; return true;
        case 'q': command.quiet = number; return true;
        default: return false;  // not a numeric key we know
    }
}

bool apply_option(const std::string& key_value, GraphicsCommand& command, std::string& error) {
    if (key_value.size() < 3 || key_value[1] != '=') {
        error = "malformed key=value pair";
        return false;
    }
    char key = key_value[0];
    std::string value = key_value.substr(2);
    if (key == 'a' || key == 't' || key == 'o' || key == 'd') {
        if (value.size() != 1) {
            error = std::string("option ") + key + " needs one letter";
            return false;
        }
        char letter = value[0];
        if (key == 'a') command.action = letter;
        if (key == 't') command.medium = letter;
        if (key == 'o') command.compression = letter;
        if (key == 'd') command.delete_target = letter;
        return true;
    }
    int number = 0;
    if (!parse_number(value, number)) {
        // Unknown keys with non-numeric values are ignored; known numeric keys must be valid.
        if (std::string("fipsvmcrxywhzCqI").find(key) != std::string::npos) {
            error = std::string("option ") + key + " needs a number";
            return false;
        }
        return true;
    }
    apply_number(key, number, command);
    return true;
}

}  // namespace

bool parse_graphics_command(const std::string& body, GraphicsCommand& command, std::string& error) {
    command = GraphicsCommand{};
    size_t semicolon = body.find(';');
    std::string options = body.substr(0, semicolon);
    if (semicolon != std::string::npos) {
        command.payload = body.substr(semicolon + 1);
    }
    size_t start = 0;
    while (start <= options.size() && !options.empty()) {
        size_t comma = options.find(',', start);
        std::string pair = options.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        if (!apply_option(pair, command, error)) {
            return false;
        }
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    return true;
}

}  // namespace witty
