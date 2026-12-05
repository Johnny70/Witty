// MODULE: window/kitty_key_encoder
// RESPONSIBILITY: Encode one key event in the Kitty keyboard protocol (CSI ... u and its functional-key forms).
// DEPENDS ON: vt/keyboard_flags.h (flag bits)
// EXPOSES: KittyKey, KittyModifiers, KittyEventType, KittyKeyEvent, encode_kitty_key
#pragma once

#include <string>
#include <vector>

namespace witty {

// number: unicode code point or functional key number; terminator: 'u', '~' or a letter (A B C D H F P Q R S).
struct KittyKey {
    int number = 0;
    char terminator = 'u';
};

// Bits of the modifier mask (the value sent on the wire is 1 + mask).
namespace KittyModifiers {
constexpr int kShift = 1;
constexpr int kAlt = 2;
constexpr int kCtrl = 4;
constexpr int kSuper = 8;
}  // namespace KittyModifiers

enum class KittyEventType { Press = 1, Repeat = 2, Release = 3 };

struct KittyKeyEvent {
    KittyKey key;
    int modifiers = 0;
    KittyEventType type = KittyEventType::Press;
    std::vector<unsigned> text;  // code points the key produces (used only with the "associated text" flag)
};

// Returns the bytes to send, or an empty string when the legacy encoding must be used instead
// (or, for a release, when nothing is to be sent). `flags` are the KeyboardFlags bits in force.
std::string encode_kitty_key(const KittyKeyEvent& event, int flags);

}  // namespace witty
