// MODULE: tests/window/key_binding_test
// RESPONSIBILITY: Test parsing of "map" lines and how bindings override the built-in shortcuts.
// DEPENDS ON: window/virtual_keys.h, window/key_binding.h, window/command_translator.h, config/config_parser.h
// EXPOSES: main
#include "check.h"
#include "config/config_parser.h"
#include "window/command_translator.h"
#include "window/key_binding.h"
#include "window/virtual_keys.h"

namespace {

int test_a_binding_is_parsed() {
    witty::KeyBinding binding;
    CHECK(witty::parse_key_binding("ctrl+shift+y new_tab", binding).empty());
    CHECK(binding.virtual_key == 'Y' && binding.ctrl && binding.shift && binding.command == witty::Command::NewTab);
    CHECK(witty::parse_key_binding("shift+f5   search", binding).empty());
    CHECK(binding.virtual_key == witty::vk::F5 && !binding.ctrl && binding.shift && binding.command == witty::Command::Search);
    CHECK(witty::parse_key_binding("ctrl+pagedown next_tab", binding).empty() && binding.virtual_key == witty::vk::NEXT);
    CHECK(witty::parse_key_binding("ctrl+shift+c none", binding).empty() && !binding.command.has_value());
    return 0;
}

int test_bad_bindings_are_refused_and_leave_the_binding_alone() {
    witty::KeyBinding binding;
    witty::parse_key_binding("ctrl+t new_tab", binding);
    CHECK(!witty::parse_key_binding("t new_tab", binding).empty());
    CHECK(!witty::parse_key_binding("alt+t new_tab", binding).empty());
    CHECK(!witty::parse_key_binding("ctrl+f13 new_tab", binding).empty());
    CHECK(!witty::parse_key_binding("ctrl+f05 new_tab", binding).empty());
    CHECK(!witty::parse_key_binding("ctrl+t fly", binding).empty());
    CHECK(!witty::parse_key_binding("ctrl+t new_tab extra", binding).empty());
    CHECK(!witty::parse_key_binding("ctrl+t", binding).empty());
    CHECK(!witty::parse_key_binding("ctrl+ new_tab", binding).empty());
    CHECK(binding.virtual_key == 'T' && binding.command == witty::Command::NewTab);
    return 0;
}

int test_bindings_win_over_built_in_shortcuts() {
    witty::ParsedConfig parsed = witty::parse_config(
        "map ctrl+shift+y new_tab\nmap ctrl+shift+c none\nmap ctrl+shift+t split_down\nmap ctrl+shift+t split_right\n");
    CHECK(parsed.issues.empty() && parsed.config.key_bindings.size() == 4);
    const std::vector<witty::KeyBinding>& bindings = parsed.config.key_bindings;
    CHECK(witty::translate_command('Y', true, true, bindings) == witty::Command::NewTab);
    CHECK(!witty::translate_command('C', true, true, bindings).has_value());          // switched off
    CHECK(witty::translate_command('T', true, true, bindings) == witty::Command::SplitRight);  // last one wins
    CHECK(witty::translate_command('V', true, true, bindings) == witty::Command::Paste);       // untouched
    CHECK(!witty::translate_command('Y', true, false, bindings).has_value());
    return 0;
}

int test_a_bad_map_line_is_reported_with_its_line_number() {
    witty::ParsedConfig parsed = witty::parse_config("padding 4\nmap ctrl+x fly\n");
    CHECK(parsed.issues.size() == 1 && parsed.issues[0].line == 2 && parsed.config.key_bindings.empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_a_binding_is_parsed() + test_bad_bindings_are_refused_and_leave_the_binding_alone() +
                   test_bindings_win_over_built_in_shortcuts() + test_a_bad_map_line_is_reported_with_its_line_number();
    return failures == 0 ? 0 : 1;
}
