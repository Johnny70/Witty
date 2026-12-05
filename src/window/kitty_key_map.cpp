// MODULE: window/kitty_key_map
// RESPONSIBILITY: Implementation of the virtual-key to Kitty-key mapping.
// DEPENDS ON: window/kitty_key_map.h
// EXPOSES: see kitty_key_map.h
#include "window/kitty_key_map.h"

#include <windows.h>

#include <cwctype>

namespace witty {

namespace {

struct FunctionalKey {
    unsigned virtual_key;
    KittyKey key;
};

constexpr FunctionalKey kFunctionalKeys[] = {
    {VK_ESCAPE, {27, 'u'}}, {VK_RETURN, {13, 'u'}}, {VK_TAB, {9, 'u'}},      {VK_BACK, {127, 'u'}},
    {VK_UP, {1, 'A'}},      {VK_DOWN, {1, 'B'}},    {VK_RIGHT, {1, 'C'}},    {VK_LEFT, {1, 'D'}},
    {VK_HOME, {1, 'H'}},    {VK_END, {1, 'F'}},     {VK_F1, {1, 'P'}},       {VK_F2, {1, 'Q'}},
    {VK_F3, {1, 'R'}},      {VK_F4, {1, 'S'}},      {VK_INSERT, {2, '~'}},   {VK_DELETE, {3, '~'}},
    {VK_PRIOR, {5, '~'}},   {VK_NEXT, {6, '~'}},    {VK_F5, {15, '~'}},      {VK_F6, {17, '~'}},
    {VK_F7, {18, '~'}},     {VK_F8, {19, '~'}},     {VK_F9, {20, '~'}},      {VK_F10, {21, '~'}},
    {VK_F11, {23, '~'}},    {VK_F12, {24, '~'}},
};

bool is_down(int virtual_key) { return (GetKeyState(virtual_key) & 0x8000) != 0; }

// The characters the key produces with the current modifiers; empty for non-text keys.
std::vector<unsigned> text_of_key(unsigned virtual_key, unsigned scan_code) {
    BYTE state[256] = {};
    if (!GetKeyboardState(state)) {
        return {};
    }
    wchar_t units[8] = {};
    constexpr UINT kDoNotChangeKeyboardState = 4;
    int count = ToUnicode(virtual_key, scan_code, state, units, 8, kDoNotChangeKeyboardState);
    std::vector<unsigned> code_points;
    for (int index = 0; index < count; ++index) {
        unsigned unit = units[index];
        bool high = unit >= 0xD800 && unit < 0xDC00;
        if (high && index + 1 < count) {
            code_points.push_back(0x10000 + ((unit - 0xD800) << 10) + (static_cast<unsigned>(units[index + 1]) - 0xDC00));
            ++index;
        } else if (unit >= 0x20 && unit != 0x7F) {
            code_points.push_back(unit);
        }
    }
    return code_points;
}

}  // namespace

std::optional<KittyKey> kitty_key_for_virtual_key(unsigned virtual_key) {
    for (const FunctionalKey& entry : kFunctionalKeys) {
        if (entry.virtual_key == virtual_key) {
            return entry.key;
        }
    }
    UINT mapped = MapVirtualKeyW(virtual_key, MAPVK_VK_TO_CHAR);
    bool is_dead_key = (mapped & 0x80000000) != 0;
    unsigned character = mapped & 0x7FFFFFFF;
    if (is_dead_key || character < 0x20) {
        return std::nullopt;
    }
    return KittyKey{static_cast<int>(std::towlower(static_cast<wint_t>(character))), 'u'};
}

std::optional<KittyKeyEvent> build_kitty_event(unsigned virtual_key, unsigned scan_code, KittyEventType type) {
    std::optional<KittyKey> key = kitty_key_for_virtual_key(virtual_key);
    if (!key.has_value()) {
        return std::nullopt;
    }
    KittyKeyEvent event;
    event.key = key.value();
    event.type = type;
    if (is_down(VK_SHIFT)) {
        event.modifiers |= KittyModifiers::kShift;
    }
    if (is_down(VK_MENU)) {
        event.modifiers |= KittyModifiers::kAlt;
    }
    if (is_down(VK_CONTROL)) {
        event.modifiers |= KittyModifiers::kCtrl;
    }
    if (is_down(VK_LWIN) || is_down(VK_RWIN)) {
        event.modifiers |= KittyModifiers::kSuper;
    }
    event.text = text_of_key(virtual_key, scan_code);
    bool alt_gr = (event.modifiers & KittyModifiers::kAlt) != 0 && (event.modifiers & KittyModifiers::kCtrl) != 0 &&
                  !event.text.empty() && event.key.terminator == 'u';
    if (alt_gr) {
        event.modifiers &= ~(KittyModifiers::kAlt | KittyModifiers::kCtrl);
    }
    return event;
}

}  // namespace witty
