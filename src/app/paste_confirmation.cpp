// MODULE: app/paste_confirmation
// RESPONSIBILITY: Implementation of paste_needs_confirmation and paste_line_count.
// DEPENDS ON: app/paste_confirmation.h
// EXPOSES: see paste_confirmation.h
#include "app/paste_confirmation.h"

namespace witty {

int paste_line_count(const std::string& text) {
    int lines = 1;
    for (size_t index = 0; index < text.size(); ++index) {
        bool is_break = text[index] == '\n' || (text[index] == '\r' && (index + 1 >= text.size() || text[index + 1] != '\n'));
        bool has_text_after = index + 1 < text.size();
        if (is_break && has_text_after) {
            ++lines;
        }
    }
    return lines;
}

bool paste_needs_confirmation(const std::string& text, bool bracketed, bool enabled) {
    return enabled && !bracketed && paste_line_count(text) > 1;
}

}  // namespace witty
