// MODULE: config/setting_schema
// RESPONSIBILITY: The one table that describes every single-value setting of witty.conf (type, range, choices, category, help text, live or restart).
// DEPENDS ON: config/config.h (allowed ranges)
// EXPOSES: SettingKind, SettingCategory, SettingSpec, all_settings, find_setting
#pragma once

#include <string>
#include <vector>

namespace witty {

enum class SettingKind { Integer, Boolean, Choice, Text, Color };

// The groups shown in the left column of the settings window, in display order.
enum class SettingCategory { Font, Window, Cursor, Behavior, Theme, Colors };

struct SettingSpec {
    std::string key;                   // the word written in witty.conf
    SettingKind kind = SettingKind::Text;
    SettingCategory category = SettingCategory::Behavior;
    std::string label;                 // short name shown to the user
    std::string description;           // one sentence shown under the label
    std::string default_value;         // as written in witty.conf; empty for Text and Color means "built in"
    int minimum = 0;                   // Integer only
    int maximum = 0;                   // Integer only
    std::vector<std::string> choices;  // Choice only, in display order
    bool applies_live = false;         // true: a saved change takes effect in a running Witty
};

// Every setting that has a single value: all of them except `map` lines. Order is display order.
// Same call, same result.
std::vector<SettingSpec> all_settings();

// Index into `settings` of the spec whose key is `key`, or -1 when there is none.
int find_setting(const std::vector<SettingSpec>& settings, const std::string& key);

}  // namespace witty
