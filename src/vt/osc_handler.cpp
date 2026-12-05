// MODULE: vt/osc_handler
// RESPONSIBILITY: Implementation of OSC string execution.
// DEPENDS ON: vt/osc_handler.h, vt/text_sanitizer.h, vt/graphics/base64.h, vt/osc_text_sizing.h
// EXPOSES: see osc_handler.h
#include "vt/osc_handler.h"

#include <cstdio>

#include "vt/graphics/base64.h"
#include "vt/osc_text_sizing.h"
#include "vt/text_sanitizer.h"

namespace witty {

namespace {

constexpr size_t kMaxOscNumberDigits = 4;

struct OscCommand {
    int number = -1;  // -1 when the string has no valid number
    std::string argument;
};

OscCommand split_command(const std::string& text) {
    size_t separator = text.find(';');
    std::string number_text = text.substr(0, separator);
    OscCommand command;
    if (number_text.empty() || number_text.size() > kMaxOscNumberDigits) {
        return command;
    }
    int number = 0;
    for (char character : number_text) {
        if (character < '0' || character > '9') {
            return command;
        }
        number = number * 10 + (character - '0');
    }
    command.number = number;
    command.argument = separator == std::string::npos ? "" : text.substr(separator + 1);
    return command;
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

// "%41" -> "A". Returns false on a malformed escape or a decoded control character.
bool percent_decode(const std::string& text, std::string& decoded) {
    decoded.clear();
    for (size_t index = 0; index < text.size(); ++index) {
        char character = text[index];
        if (character == '%') {
            if (index + 2 >= text.size()) {
                return false;
            }
            int high = hex_value(text[index + 1]);
            int low = hex_value(text[index + 2]);
            if (high < 0 || low < 0) {
                return false;
            }
            character = static_cast<char>(high * 16 + low);
            index += 2;
        }
        unsigned char byte = static_cast<unsigned char>(character);
        if (byte < 0x20 || byte == 0x7F) {
            return false;
        }
        decoded += character;
    }
    return true;
}

void set_title(Screen& screen, const OscCommand& command) {
    screen.host_events().title = sanitize_text(command.argument, false, kMaxTitleBytes);
}

// OSC 7 ; file://host/path
void set_working_directory(Screen& screen, const OscCommand& command) {
    const std::string scheme = "file://";
    if (command.argument.compare(0, scheme.size(), scheme) != 0) {
        return;
    }
    size_t path_start = command.argument.find('/', scheme.size());
    if (path_start == std::string::npos) {
        return;
    }
    std::string path;
    if (!percent_decode(command.argument.substr(path_start), path) ||
        path.size() > kMaxWorkingDirectoryBytes) {
        return;
    }
    screen.host_events().working_directory = path;
}

// Returns the value of "id=" in a ':' separated parameter list, or "".
std::string hyperlink_id(const std::string& parameters) {
    const std::string key = "id=";
    size_t start = 0;
    while (start <= parameters.size()) {
        size_t end = parameters.find(':', start);
        std::string part = parameters.substr(start, end == std::string::npos ? end : end - start);
        if (part.compare(0, key.size(), key) == 0) {
            return part.substr(key.size());
        }
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    return "";
}

// OSC 8 ; params ; uri   (an empty uri ends the link)
void set_hyperlink(Screen& screen, const OscCommand& command) {
    size_t separator = command.argument.find(';');
    if (separator == std::string::npos) {
        return;
    }
    std::string uri = command.argument.substr(separator + 1);
    std::uint32_t id = 0;
    if (!uri.empty()) {
        id = screen.hyperlinks().intern(uri, hyperlink_id(command.argument.substr(0, separator)));
    }
    screen.set_current_hyperlink(id);
}

// OSC 133 ; A   marks the start of a prompt. The other letters (B, C, D) are accepted and ignored.
void mark_shell_integration(Screen& screen, const OscCommand& command) {
    if (!command.argument.empty() && command.argument[0] == 'A') {
        screen.mark_prompt();
    }
}

void reply_with_color(const OscCommand& command, const Rgb& color, const ReplySink& reply) {
    if (command.argument != "?") {
        return;
    }
    char buffer[40];
    std::snprintf(buffer, sizeof(buffer), "\x1b]%d;rgb:%02x%02x/%02x%02x/%02x%02x\x1b\\",
                  command.number, color.red, color.red, color.green, color.green, color.blue,
                  color.blue);
    reply(buffer);
}

// OSC 52 ; selection ; base64 text. Writes only; a "?" request is never answered.
void write_clipboard(Screen& screen, const OscCommand& command) {
    size_t separator = command.argument.find(';');
    if (separator == std::string::npos) {
        return;
    }
    std::string encoded = command.argument.substr(separator + 1);
    std::string decoded;
    if (encoded.empty() || encoded == "?" || !decode_base64(encoded, decoded)) {
        return;
    }
    screen.host_events().clipboard_write = sanitize_text(decoded, true, kMaxClipboardWriteBytes);
}

}  // namespace

void handle_osc(Screen& screen, const std::string& text, const ReplySink& reply) {
    OscCommand command = split_command(text);
    switch (command.number) {
        case 0:
        case 2: set_title(screen, command); break;
        case 7: set_working_directory(screen, command); break;
        case 8: set_hyperlink(screen, command); break;
        case 10: reply_with_color(command, screen.theme().foreground, reply); break;
        case 11: reply_with_color(command, screen.theme().background, reply); break;
        case 12: reply_with_color(command, screen.theme().foreground, reply); break;
        case 52: write_clipboard(screen, command); break;
        case 66: handle_text_sizing(screen, command.argument); break;
        case 133: mark_shell_integration(screen, command); break;
        default: break;
    }
}

}  // namespace witty
