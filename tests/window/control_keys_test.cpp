// MODULE: tests/window/control_keys_test
// RESPONSIBILITY: Test translate_control_key.
// DEPENDS ON: window/control_keys.h, window/virtual_keys.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "window/control_keys.h"
#include "window/virtual_keys.h"

namespace {

int test_plain_keys() {
    CHECK(witty::translate_control_key(witty::vk::RETURN, false, false, false) == "\r");
    CHECK(witty::translate_control_key(witty::vk::BACK, false, false, false) == "\x7f");
    CHECK(witty::translate_control_key(witty::vk::TAB, false, false, false) == "\t");
    CHECK(witty::translate_control_key(witty::vk::TAB, false, true, false) == "\x1b[Z");
    CHECK(witty::translate_control_key(witty::vk::ESCAPE, false, false, false) == "\x1b");
    CHECK(witty::translate_control_key('A', false, false, false).empty());  // letters are text
    return 0;
}

int test_control_letters_and_symbols() {
    CHECK(witty::translate_control_key('A', true, false, false) == "\x01");
    CHECK(witty::translate_control_key('C', true, false, false) == "\x03");
    CHECK(witty::translate_control_key('Z', true, false, false) == "\x1a");
    CHECK(witty::translate_control_key(witty::vk::SPACE, true, false, false) == std::string(1, '\0'));
    CHECK(witty::translate_control_key(witty::vk::OEM_CLOSE_BRACKET, true, false, false) == "\x1d");
    CHECK(witty::translate_control_key('1', true, false, false).empty());
    return 0;
}

int test_alt_adds_escape() {
    CHECK(witty::translate_control_key(witty::vk::BACK, false, false, true) == "\x1b\x7f");
    CHECK(witty::translate_control_key('B', true, false, true) == "\x1b\x02");
    CHECK(witty::translate_control_key('B', false, false, true).empty());
    return 0;
}

}  // namespace

int main() { return test_plain_keys() + test_control_letters_and_symbols() + test_alt_adds_escape() == 0 ? 0 : 1; }
