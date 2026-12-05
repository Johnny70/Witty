// MODULE: window/kitty_key_encoder
// RESPONSIBILITY: Implementation of encode_kitty_key.
// DEPENDS ON: window/kitty_key_encoder.h, vt/keyboard_flags.h
// EXPOSES: see kitty_key_encoder.h
#include "window/kitty_key_encoder.h"

#include "vt/keyboard_flags.h"

namespace witty {

namespace {

constexpr int kEscape = 27;
constexpr int kEnter = 13;
constexpr int kTab = 9;
constexpr int kBackspace = 127;

bool has_flag(int flags, int bit) { return (flags & bit) != 0; }

bool is_functional(const KittyKey& key) { return key.terminator != 'u'; }

bool is_enter_tab_or_backspace(const KittyKey& key) {
    return key.number == kEnter || key.number == kTab || key.number == kBackspace;
}

// "mods" or "mods:type"; empty when it is the default (no modifiers, press).
std::string modifier_field(const KittyKeyEvent& event, int flags) {
    bool with_type = has_flag(flags, KeyboardFlags::kReportEventTypes) && event.type != KittyEventType::Press;
    if (event.modifiers == 0 && !with_type) {
        return "";
    }
    std::string field = std::to_string(1 + event.modifiers);
    if (with_type) {
        field += ":" + std::to_string(static_cast<int>(event.type));
    }
    return field;
}

std::string text_field(const KittyKeyEvent& event, int flags) {
    bool wanted = has_flag(flags, KeyboardFlags::kReportAssociatedText) &&
                  has_flag(flags, KeyboardFlags::kReportAllKeysAsEscapeCodes) &&
                  event.type != KittyEventType::Release && !is_enter_tab_or_backspace(event.key);
    std::string field;
    for (size_t index = 0; wanted && index < event.text.size(); ++index) {
        field += (index == 0 ? "" : ":") + std::to_string(event.text[index]);
    }
    return field;
}

std::string encode_functional(const KittyKeyEvent& event, int flags) {
    std::string modifiers = modifier_field(event, flags);
    if (modifiers.empty()) {
        return "";  // plain press: the legacy sequence is already unambiguous
    }
    std::string sequence = "\x1b[";
    if (event.key.terminator == '~') {
        sequence += std::to_string(event.key.number);
    } else {
        sequence += "1";
    }
    return sequence + ";" + modifiers + event.key.terminator;
}

bool unicode_key_needs_escape_code(const KittyKeyEvent& event, int flags) {
    if (has_flag(flags, KeyboardFlags::kReportAllKeysAsEscapeCodes)) {
        return true;
    }
    if (!has_flag(flags, KeyboardFlags::kDisambiguate)) {
        return false;
    }
    if (event.key.number == kEscape) {
        return true;
    }
    if (event.type == KittyEventType::Release) {
        return false;  // releases of text keys, Enter, Tab and Backspace need "all keys as escape codes"
    }
    if (is_enter_tab_or_backspace(event.key)) {
        return event.modifiers != 0;
    }
    int not_text_modifiers = KittyModifiers::kAlt | KittyModifiers::kCtrl | KittyModifiers::kSuper;
    return (event.modifiers & not_text_modifiers) != 0;
}

std::string encode_unicode(const KittyKeyEvent& event, int flags) {
    if (!unicode_key_needs_escape_code(event, flags)) {
        return "";
    }
    std::string modifiers = modifier_field(event, flags);
    std::string text = text_field(event, flags);
    std::string sequence = "\x1b[" + std::to_string(event.key.number);
    if (!modifiers.empty() || !text.empty()) {
        sequence += ";" + modifiers;
    }
    if (!text.empty()) {
        sequence += ";" + text;
    }
    return sequence + "u";
}

}  // namespace

std::string encode_kitty_key(const KittyKeyEvent& event, int flags) {
    if (flags == 0) {
        return "";
    }
    if (event.type == KittyEventType::Release && !has_flag(flags, KeyboardFlags::kReportEventTypes)) {
        return "";
    }
    if (is_functional(event.key)) {
        return encode_functional(event, flags);
    }
    return encode_unicode(event, flags);
}

}  // namespace witty
