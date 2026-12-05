// MODULE: tests/window/key_translator_test
// RESPONSIBILITY: Test virtual-key to escape-sequence translation.
// DEPENDS ON: window/virtual_keys.h, window/key_translator.h
// EXPOSES: main
#include "check.h"
#include "window/key_translator.h"
#include "window/virtual_keys.h"

namespace {

int test_plain_keys() {
    CHECK(witty::translate_virtual_key(witty::vk::UP, false, false, false) == "\x1b[A");
    CHECK(witty::translate_virtual_key(witty::vk::HOME, false, false, false) == "\x1b[H");
    CHECK(witty::translate_virtual_key(witty::vk::F1, false, false, false) == "\x1bOP");
    CHECK(witty::translate_virtual_key(witty::vk::DELETE_KEY, false, false, false) == "\x1b[3~");
    CHECK(witty::translate_virtual_key(witty::vk::F12, false, false, false) == "\x1b[24~");
    return 0;
}

int test_modifiers() {
    CHECK(witty::translate_virtual_key(witty::vk::LEFT, true, false, false) == "\x1b[1;5D");
    CHECK(witty::translate_virtual_key(witty::vk::RIGHT, false, true, false) == "\x1b[1;2C");
    CHECK(witty::translate_virtual_key(witty::vk::NEXT, true, true, false) == "\x1b[6;6~");
    CHECK(witty::translate_virtual_key(witty::vk::F1, true, false, false) == "\x1b[1;5P");
    return 0;
}

int test_application_cursor_keys_use_ss3_for_plain_cursor_keys() {
    CHECK(witty::translate_virtual_key(witty::vk::UP, false, false, true) == "OA");
    CHECK(witty::translate_virtual_key(witty::vk::DOWN, false, false, true) == "OB");
    CHECK(witty::translate_virtual_key(witty::vk::RIGHT, false, false, true) == "OC");
    CHECK(witty::translate_virtual_key(witty::vk::LEFT, false, false, true) == "OD");
    CHECK(witty::translate_virtual_key(witty::vk::HOME, false, false, true) == "OH");
    CHECK(witty::translate_virtual_key(witty::vk::END, false, false, true) == "OF");
    return 0;
}

int test_application_cursor_keys_keep_csi_with_modifiers_and_other_keys() {
    CHECK(witty::translate_virtual_key(witty::vk::LEFT, true, false, true) == "[1;5D");
    CHECK(witty::translate_virtual_key(witty::vk::UP, false, true, true) == "[1;2A");
    CHECK(witty::translate_virtual_key(witty::vk::DELETE_KEY, false, false, true) == "[3~");
    CHECK(witty::translate_virtual_key(witty::vk::PRIOR, false, false, true) == "[5~");
    CHECK(witty::translate_virtual_key(witty::vk::F1, false, false, true) == "OP");
    return 0;
}

int test_text_keys_give_empty() {
    CHECK(witty::translate_virtual_key('A', false, false, false).empty());
    CHECK(witty::translate_virtual_key(witty::vk::RETURN, false, false, false).empty());
    return 0;
}

int test_alt_adds_two_to_the_modifier_code() {
    CHECK(witty::translate_virtual_key(witty::vk::LEFT, false, false, true, false) == "\x1b[1;3D");
    CHECK(witty::translate_virtual_key(witty::vk::LEFT, true, true, true, false) == "\x1b[1;8D");
    CHECK(witty::translate_virtual_key(witty::vk::DELETE_KEY, false, false, true, false) == "\x1b[3;3~");
    CHECK(witty::translate_virtual_key(witty::vk::UP, false, false, false, false) == "\x1b[A");
    return 0;
}

}  // namespace

int main() {
    int failures = test_alt_adds_two_to_the_modifier_code() + test_plain_keys() + test_modifiers() +
                   test_application_cursor_keys_use_ss3_for_plain_cursor_keys() +
                   test_application_cursor_keys_keep_csi_with_modifiers_and_other_keys() +
                   test_text_keys_give_empty();
    return failures == 0 ? 0 : 1;
}
