// MODULE: config/config_text_edit
// RESPONSIBILITY: Change or remove one setting in the text of witty.conf and leave every other line, comment and blank line as it was.
// DEPENDS ON: config/config_line.h, config/setting_schema.h, config/setting_validation.h
// EXPOSES: TextEdit, with_setting_value, without_setting
#pragma once

#include <string>

namespace witty {

struct TextEdit {
    std::string text;   // the new file text; the unchanged input when `error` is set
    std::string error;  // empty when the edit was made
};

// Sets `key` to `value`. `key` must be a single-value setting of the setting table and `value`
// must pass its validation, otherwise `error` says why and nothing changes.
// If the key is already in the text, the last line with that key is replaced (the last line is
// the one that counts when the file is read) and keeps its place. Otherwise the line is added at
// the end, except `theme`, which goes first because it resets the single colors below it.
// The line ending style of the text (\n or \r\n) is kept; the result always ends with one.
TextEdit with_setting_value(const std::string& text, const std::string& key, const std::string& value);

// Removes every line that sets `key`, so the setting falls back to its built-in value.
// An unknown key gives an error. A key that is not in the text changes nothing.
TextEdit without_setting(const std::string& text, const std::string& key);

}  // namespace witty
