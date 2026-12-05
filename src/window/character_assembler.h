// MODULE: window/character_assembler
// RESPONSIBILITY: Combine UTF-16 code units from WM_CHAR (surrogate pairs) into UTF-8.
// DEPENDS ON: text/text_encoding.h, log/log.h
// EXPOSES: CharacterAssembler
#pragma once

#include <string>

namespace witty {

class CharacterAssembler {
public:
    // Returns true and fills `utf8` when `unit` completes a character. A high surrogate
    // returns false and waits for the low one. A lone low surrogate is logged and dropped.
    bool feed(wchar_t unit, std::string& utf8);

private:
    wchar_t pending_high_surrogate_ = 0;
};

}  // namespace witty
