// MODULE: settings_ui/panel_text
// RESPONSIBILITY: Implementation of the UTF-8 helpers of the painted settings window.
// DEPENDS ON: settings_ui/panel_text.h
// EXPOSES: see panel_text.h
#include "settings_ui/panel_text.h"

namespace witty {

namespace {

bool is_continuation(unsigned char byte) { return (byte & 0xC0) == 0x80; }

}  // namespace

std::vector<char32_t> decode_utf8(const std::string& text) {
    std::vector<char32_t> result;
    size_t position = 0;
    while (position < text.size()) {
        unsigned char lead = static_cast<unsigned char>(text[position]);
        size_t length = lead < 0x80 ? 1 : (lead >> 5) == 0x6 ? 2 : (lead >> 4) == 0xE ? 3 : (lead >> 3) == 0x1E ? 4 : 0;
        char32_t code = length == 1 ? lead : length == 2 ? (lead & 0x1F) : length == 3 ? (lead & 0x0F) : (lead & 0x07);
        bool valid = length != 0 && position + length <= text.size();
        for (size_t step = 1; valid && step < length; ++step) {
            unsigned char next = static_cast<unsigned char>(text[position + step]);
            valid = is_continuation(next);
            code = (code << 6) | (next & 0x3F);
        }
        result.push_back(valid ? code : 0xFFFD);
        position += valid ? length : 1;
    }
    return result;
}

size_t previous_char_start(const std::string& text, size_t position) {
    if (position > text.size()) {
        position = text.size();
    }
    while (position > 0) {
        --position;
        if (!is_continuation(static_cast<unsigned char>(text[position]))) {
            break;
        }
    }
    return position;
}

size_t next_char_start(const std::string& text, size_t position) {
    if (position >= text.size()) {
        return text.size();
    }
    ++position;
    while (position < text.size() && is_continuation(static_cast<unsigned char>(text[position]))) {
        ++position;
    }
    return position;
}

std::vector<std::string> wrap_text(const std::string& text, size_t max_chars) {
    std::vector<std::string> lines;
    std::string line;
    size_t line_chars = 0;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(' ', start);
        if (end == std::string::npos) {
            end = text.size();
        }
        std::string word = text.substr(start, end - start);
        size_t word_chars = decode_utf8(word).size();
        if (!line.empty() && line_chars + 1 + word_chars > max_chars) {
            lines.push_back(line);
            line.clear();
            line_chars = 0;
        }
        line += (line.empty() ? "" : " ") + word;
        line_chars += (line_chars == 0 ? 0 : 1) + word_chars;
        start = end + 1;
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}

std::string sanitize_line(const std::string& text) {
    std::string result = text;
    for (char& character : result) {
        if (static_cast<unsigned char>(character) < 0x20 || character == 0x7F) {
            character = ' ';
        }
    }
    return result;
}

}  // namespace witty
