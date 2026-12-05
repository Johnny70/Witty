// MODULE: config/setting_validation
// RESPONSIBILITY: Check one text value against the SettingSpec of its key.
// DEPENDS ON: config/setting_schema.h, theme/hex_color.h
// EXPOSES: validate_setting_value, trim_text
#pragma once

#include <string>

#include "config/setting_schema.h"

namespace witty {

// Returns "" when `value` is allowed for `spec`, otherwise the reason it is not.
// Integer: whole number inside [minimum, maximum]. Boolean: true or false. Choice: one of the
// choices. Text: 1-64 characters, only letters, digits, spaces and "-". Color: #rrggbb.
std::string validate_setting_value(const SettingSpec& spec, const std::string& value);

// `text` without leading and trailing white space.
std::string trim_text(const std::string& text);

}  // namespace witty
