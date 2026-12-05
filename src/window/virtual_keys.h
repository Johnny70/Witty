// MODULE: window/virtual_keys
// RESPONSIBILITY: Platform-independent virtual key codes; the values equal the Windows VK_ codes, other platforms map to them.
// DEPENDS ON: standard library only
// EXPOSES: witty::vk constants
#pragma once

namespace witty {
namespace vk {

constexpr unsigned BACK = 0x08;
constexpr unsigned TAB = 0x09;
constexpr unsigned RETURN = 0x0D;
constexpr unsigned SHIFT = 0x10;
constexpr unsigned CONTROL = 0x11;
constexpr unsigned MENU = 0x12;  // the Alt key
constexpr unsigned ESCAPE = 0x1B;
constexpr unsigned SPACE = 0x20;
constexpr unsigned PRIOR = 0x21;  // Page Up
constexpr unsigned NEXT = 0x22;   // Page Down
constexpr unsigned END = 0x23;
constexpr unsigned HOME = 0x24;
constexpr unsigned LEFT = 0x25;
constexpr unsigned UP = 0x26;
constexpr unsigned RIGHT = 0x27;
constexpr unsigned DOWN = 0x28;
constexpr unsigned INSERT = 0x2D;
constexpr unsigned DELETE_KEY = 0x2E;
constexpr unsigned LWIN = 0x5B;
constexpr unsigned RWIN = 0x5C;
constexpr unsigned F1 = 0x70;
constexpr unsigned F2 = 0x71;
constexpr unsigned F3 = 0x72;
constexpr unsigned F4 = 0x73;
constexpr unsigned F5 = 0x74;
constexpr unsigned F6 = 0x75;
constexpr unsigned F7 = 0x76;
constexpr unsigned F8 = 0x77;
constexpr unsigned F9 = 0x78;
constexpr unsigned F10 = 0x79;
constexpr unsigned F11 = 0x7A;
constexpr unsigned F12 = 0x7B;
constexpr unsigned OEM_COMMA = 0xBC;
constexpr unsigned OEM_PERIOD = 0xBE;
constexpr unsigned OEM_OPEN_BRACKET = 0xDB;   // VK_OEM_4
constexpr unsigned OEM_CLOSE_BRACKET = 0xDD;  // VK_OEM_6

}  // namespace vk
}  // namespace witty
