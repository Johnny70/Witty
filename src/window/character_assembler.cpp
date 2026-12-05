// MODULE: window/character_assembler
// RESPONSIBILITY: Implementation of CharacterAssembler.
// DEPENDS ON: window/character_assembler.h
// EXPOSES: see character_assembler.h
#include "window/character_assembler.h"

#include "log/log.h"
#include "text/text_encoding.h"

namespace witty {

bool CharacterAssembler::feed(wchar_t unit, std::string& utf8) {
    std::wstring text;
    if (unit >= 0xD800 && unit <= 0xDBFF) {
        pending_high_surrogate_ = unit;
        return false;
    }
    if (unit >= 0xDC00 && unit <= 0xDFFF) {
        if (pending_high_surrogate_ == 0) {
            log_error("window", "low surrogate without preceding high surrogate dropped");
            return false;
        }
        text.push_back(pending_high_surrogate_);
        pending_high_surrogate_ = 0;
    }
    text.push_back(unit);
    utf8 = utf8_from_utf16(text);
    return true;
}

}  // namespace witty
