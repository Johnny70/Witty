// MODULE: tests/window/kitty_key_encoder_test
// RESPONSIBILITY: Test the Kitty keyboard protocol encoding of single key events.
// DEPENDS ON: window/kitty_key_encoder.h
// EXPOSES: main
#include "check.h"
#include "vt/keyboard_flags.h"
#include "window/kitty_key_encoder.h"

namespace {

using witty::KittyEventType;
using witty::KittyKey;
using witty::KittyKeyEvent;
namespace Flag = witty::KeyboardFlags;
namespace Mod = witty::KittyModifiers;

KittyKeyEvent event_of(KittyKey key, int modifiers = 0, KittyEventType type = KittyEventType::Press) {
    KittyKeyEvent event;
    event.key = key;
    event.modifiers = modifiers;
    event.type = type;
    return event;
}

const KittyKey kA{97, 'u'};
const KittyKey kEscapeKey{27, 'u'};
const KittyKey kEnterKey{13, 'u'};
const KittyKey kTabKey{9, 'u'};
const KittyKey kUp{1, 'A'};
const KittyKey kDelete{3, '~'};

int test_no_flags_means_legacy() {
    CHECK(witty::encode_kitty_key(event_of(kEscapeKey), 0).empty());
    CHECK(witty::encode_kitty_key(event_of(kA, Mod::kCtrl), 0).empty());
    return 0;
}

int test_disambiguate() {
    int flags = Flag::kDisambiguate;
    CHECK(witty::encode_kitty_key(event_of(kEscapeKey), flags) == "\x1b[27u");
    CHECK(witty::encode_kitty_key(event_of(kA, Mod::kCtrl), flags) == "\x1b[97;5u");
    CHECK(witty::encode_kitty_key(event_of(kA, Mod::kAlt | Mod::kShift), flags) == "\x1b[97;4u");
    CHECK(witty::encode_kitty_key(event_of(kA), flags).empty());
    CHECK(witty::encode_kitty_key(event_of(kA, Mod::kShift), flags).empty());
    CHECK(witty::encode_kitty_key(event_of(kEnterKey), flags).empty());
    CHECK(witty::encode_kitty_key(event_of(kEnterKey, Mod::kCtrl), flags) == "\x1b[13;5u");
    CHECK(witty::encode_kitty_key(event_of(kTabKey, Mod::kShift), flags) == "\x1b[9;2u");
    return 0;
}

int test_functional_keys() {
    int flags = Flag::kDisambiguate;
    CHECK(witty::encode_kitty_key(event_of(kUp), flags).empty());
    CHECK(witty::encode_kitty_key(event_of(kUp, Mod::kCtrl), flags) == "\x1b[1;5A");
    CHECK(witty::encode_kitty_key(event_of(kDelete, Mod::kAlt), flags) == "\x1b[3;3~");
    return 0;
}

int test_event_types() {
    int flags = Flag::kDisambiguate | Flag::kReportEventTypes;
    CHECK(witty::encode_kitty_key(event_of(kUp, 0, KittyEventType::Release), flags) == "\x1b[1;1:3A");
    CHECK(witty::encode_kitty_key(event_of(kUp, Mod::kShift, KittyEventType::Repeat), flags) == "\x1b[1;2:2A");
    CHECK(witty::encode_kitty_key(event_of(kEscapeKey, 0, KittyEventType::Release), flags) == "\x1b[27;1:3u");
    CHECK(witty::encode_kitty_key(event_of(kA, 0, KittyEventType::Release), flags).empty());
    CHECK(witty::encode_kitty_key(event_of(kUp, 0, KittyEventType::Release), Flag::kDisambiguate).empty());
    return 0;
}

int test_all_keys_as_escape_codes() {
    int flags = Flag::kReportAllKeysAsEscapeCodes;
    CHECK(witty::encode_kitty_key(event_of(kA), flags) == "\x1b[97u");
    CHECK(witty::encode_kitty_key(event_of(kA, Mod::kShift), flags) == "\x1b[97;2u");
    CHECK(witty::encode_kitty_key(event_of(kEnterKey), flags) == "\x1b[13u");
    flags |= Flag::kReportEventTypes;
    CHECK(witty::encode_kitty_key(event_of(kA, 0, KittyEventType::Release), flags) == "\x1b[97;1:3u");
    return 0;
}

int test_associated_text() {
    int flags = Flag::kReportAllKeysAsEscapeCodes | Flag::kReportAssociatedText;
    KittyKeyEvent plain = event_of(kA);
    plain.text = {97};
    CHECK(witty::encode_kitty_key(plain, flags) == "\x1b[97;;97u");
    KittyKeyEvent shifted = event_of(kA, Mod::kShift);
    shifted.text = {65};
    CHECK(witty::encode_kitty_key(shifted, flags) == "\x1b[97;2;65u");
    KittyKeyEvent enter = event_of(kEnterKey);
    enter.text = {13};
    CHECK(witty::encode_kitty_key(enter, flags) == "\x1b[13u");
    return 0;
}

}  // namespace

int main() {
    int failures = test_no_flags_means_legacy() + test_disambiguate() + test_functional_keys() + test_event_types() +
                   test_all_keys_as_escape_codes() + test_associated_text();
    return failures == 0 ? 0 : 1;
}
