// MODULE: app/paste_text
// RESPONSIBILITY: Implementation of paste sanitizing.
// DEPENDS ON: app/paste_text.h
// EXPOSES: see paste_text.h
#include "app/paste_text.h"

namespace witty {

std::string prepare_paste_text(const std::string& text, bool bracketed) {
    std::string safe;
    for (size_t index = 0; index < text.size(); ++index) {
        unsigned char character = static_cast<unsigned char>(text[index]);
        if (character == '\r') {
            bool is_crlf = index + 1 < text.size() && text[index + 1] == '\n';
            index += is_crlf ? 1 : 0;
            safe.push_back('\r');
        } else if (character == '\n') {
            safe.push_back('\r');
        } else if (character == '\t' || (character >= 0x20 && character != 0x7F)) {
            safe.push_back(static_cast<char>(character));
        }
    }
    if (safe.empty() || !bracketed) {
        return safe;
    }
    return "\x1b[200~" + safe + "\x1b[201~";
}

}  // namespace witty
