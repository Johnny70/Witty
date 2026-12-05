// MODULE: vt/osc_text_sizing
// RESPONSIBILITY: Implementation of handle_text_sizing.
// DEPENDS ON: vt/osc_text_sizing.h, vt/text_sanitizer.h, vt/utf8_decoder.h, vt/char_width.h
// EXPOSES: see osc_text_sizing.h
#include "vt/osc_text_sizing.h"

#include <cstdint>
#include <vector>

#include "vt/char_width.h"
#include "vt/text_sanitizer.h"
#include "vt/utf8_decoder.h"

namespace witty {

namespace {

constexpr int kMaxScale = 7;
constexpr int kMaxWidth = 7;
constexpr int kMaxReservedCells = 512;

struct SizingMetadata {
    int scale = 1;
    int width = 0;
    bool valid = true;
};

// A one-digit value "0".."9" or invalid (-1).
int single_digit(const std::string& text) {
    return text.size() == 1 && text[0] >= '0' && text[0] <= '9' ? text[0] - '0' : -1;
}

SizingMetadata parse_metadata(const std::string& metadata) {
    SizingMetadata result;
    size_t start = 0;
    while (start <= metadata.size() && !metadata.empty()) {
        size_t end = metadata.find(':', start);
        std::string part = metadata.substr(start, end == std::string::npos ? end : end - start);
        size_t equals = part.find('=');
        if (equals != 1) {
            result.valid = false;
            return result;
        }
        int value = single_digit(part.substr(2));
        if (part[0] == 's') {
            result.valid = result.valid && value >= 1 && value <= kMaxScale;
            result.scale = value;
        } else if (part[0] == 'w') {
            result.valid = result.valid && value >= 0 && value <= kMaxWidth;
            result.width = value;
        }
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    return result;
}

}  // namespace

void handle_text_sizing(Screen& screen, const std::string& argument) {
    size_t separator = argument.find(';');
    if (separator == std::string::npos) {
        return;
    }
    SizingMetadata metadata = parse_metadata(argument.substr(0, separator));
    if (!metadata.valid) {
        return;
    }
    std::string text = sanitize_text(argument.substr(separator + 1), false, kMaxTextSizingBytes);
    Utf8Decoder decoder;
    std::vector<char32_t> codepoints;
    for (char character : text) {
        decoder.feed(static_cast<std::uint8_t>(character), codepoints);
    }
    int natural_cells = 0;
    for (char32_t codepoint : codepoints) {
        natural_cells += char_width(codepoint);
        screen.put_codepoint(codepoint);
    }
    int reserved_cells = metadata.width > 0 ? metadata.width : natural_cells * metadata.scale;
    if (metadata.width == 0 && metadata.scale == 1) {
        return;
    }
    if (reserved_cells > kMaxReservedCells) {
        reserved_cells = kMaxReservedCells;
    }
    for (int cell = natural_cells; cell < reserved_cells; ++cell) {
        screen.put_codepoint(U' ');
    }
}

}  // namespace witty
