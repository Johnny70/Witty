// MODULE: config/config_parser
// RESPONSIBILITY: Parse the text of witty.conf into a Config, validating every value.
// DEPENDS ON: config/config.h, config/custom_themes.h
// EXPOSES: ConfigIssue, ParsedConfig, parse_config
#pragma once

#include <string>
#include <vector>

#include "config/config.h"
#include "config/custom_themes.h"

namespace witty {

struct ConfigIssue {
    int line = 0;  // 1-based
    std::string message;
};

struct ParsedConfig {
    Config config;                    // defaults for everything missing or invalid
    std::vector<ConfigIssue> issues;  // one per rejected line, never silently dropped
};

// Format: one "key value" per line; "#" starts a comment line; blank lines are ignored.
// Keys: font_family, font_size, scrollback_lines, window_width, window_height, foreground,
// background, color0 ... color15 (the last three kinds are colors written #rrggbb).
// font_family may only contain letters, digits, spaces and "-" (max 64 characters).
// Unknown keys, bad numbers and out-of-range values become issues and are skipped.
// `theme <name>` accepts a built-in theme or one of `custom_themes`; any other name is an issue.
ParsedConfig parse_config(const std::string& text, const std::vector<CustomTheme>& custom_themes = {});

}  // namespace witty
