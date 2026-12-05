// MODULE: config/config_line
// RESPONSIBILITY: Implementation of split_config_line.
// DEPENDS ON: config/config_line.h
// EXPOSES: see config_line.h
#include "config/config_line.h"

#include "config/setting_validation.h"

namespace witty {

ConfigLine split_config_line(const std::string& raw_line) {
    ConfigLine result;
    std::string line = trim_text(raw_line);
    if (line.empty() || line[0] == '#') {
        return result;
    }
    size_t separator = line.find_first_of(" \t=");
    result.is_setting = true;
    result.key = line.substr(0, separator);
    if (separator == std::string::npos) {
        return result;
    }
    result.value = trim_text(line.substr(separator));
    if (!result.value.empty() && result.value[0] == '=') {
        result.value = trim_text(result.value.substr(1));
    }
    return result;
}

}  // namespace witty
