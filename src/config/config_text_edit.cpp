// MODULE: config/config_text_edit
// RESPONSIBILITY: Implementation of with_setting_value and without_setting.
// DEPENDS ON: config/config_text_edit.h
// EXPOSES: see config_text_edit.h
#include "config/config_text_edit.h"

#include <sstream>
#include <vector>

#include "config/config_line.h"
#include "config/setting_schema.h"
#include "config/setting_validation.h"

namespace witty {

namespace {

// The lines of `text` without their line ending.
std::vector<std::string> split_lines(const std::string& text) {
    std::vector<std::string> lines;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    return lines;
}

std::string join_lines(const std::vector<std::string>& lines, const std::string& line_ending) {
    std::string text;
    for (const std::string& line : lines) {
        text += line + line_ending;
    }
    return text;
}

std::string line_ending_of(const std::string& text) {
    return text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
}

bool line_sets_key(const std::string& line, const std::string& key) {
    ConfigLine parsed = split_config_line(line);
    return parsed.is_setting && parsed.key == key;
}

TextEdit failed(const std::string& text, const std::string& reason) { return {text, reason}; }

}  // namespace

TextEdit with_setting_value(const std::string& text, const std::string& key, const std::string& value) {
    std::vector<SettingSpec> settings = all_settings();
    int index = find_setting(settings, key);
    if (index < 0) {
        return failed(text, "unknown setting: " + key);
    }
    std::string reason = validate_setting_value(settings[static_cast<size_t>(index)], value);
    if (!reason.empty()) {
        return failed(text, reason);
    }
    std::vector<std::string> lines = split_lines(text);
    std::string new_line = key + " " + value;
    int last_match = -1;
    for (size_t position = 0; position < lines.size(); ++position) {
        if (line_sets_key(lines[position], key)) {
            last_match = static_cast<int>(position);
        }
    }
    if (last_match >= 0) {
        lines[static_cast<size_t>(last_match)] = new_line;
    } else if (key == "theme") {
        lines.insert(lines.begin(), new_line);
    } else {
        lines.push_back(new_line);
    }
    return {join_lines(lines, line_ending_of(text)), ""};
}

TextEdit without_setting(const std::string& text, const std::string& key) {
    if (find_setting(all_settings(), key) < 0) {
        return failed(text, "unknown setting: " + key);
    }
    std::vector<std::string> kept;
    for (const std::string& line : split_lines(text)) {
        if (!line_sets_key(line, key)) {
            kept.push_back(line);
        }
    }
    if (kept.size() == split_lines(text).size()) {
        return {text, ""};
    }
    return {join_lines(kept, line_ending_of(text)), ""};
}

}  // namespace witty
