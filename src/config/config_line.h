// MODULE: config/config_line
// RESPONSIBILITY: Split one line of witty.conf into key and value; the one place that knows the line syntax.
// DEPENDS ON: config/setting_validation.h (trim_text)
// EXPOSES: ConfigLine, split_config_line
#pragma once

#include <string>

namespace witty {

struct ConfigLine {
    bool is_setting = false;  // false for blank lines and "#" comment lines
    std::string key;
    std::string value;        // empty when the line has a key but no value
};

// "key value", "key = value" and "key=value" are all accepted. Leading and trailing white space
// (including a trailing \r) is ignored.
ConfigLine split_config_line(const std::string& raw_line);

}  // namespace witty
