// MODULE: tests/window/command_translator_test
// RESPONSIBILITY: Test which key presses are terminal commands.
// DEPENDS ON: window/virtual_keys.h, window/command_translator.h
// EXPOSES: main
#include "check.h"
#include "window/command_translator.h"
#include "window/virtual_keys.h"

namespace {

int test_copy_and_paste_shortcuts() {
    CHECK(witty::translate_command('C', true, true) == witty::Command::Copy);
    CHECK(witty::translate_command('V', true, true) == witty::Command::Paste);
    CHECK(witty::translate_command(witty::vk::INSERT, false, true) == witty::Command::Paste);
    return 0;
}

int test_scroll_shortcuts() {
    CHECK(witty::translate_command(witty::vk::PRIOR, false, true) == witty::Command::ScrollPageUp);
    CHECK(witty::translate_command(witty::vk::NEXT, false, true) == witty::Command::ScrollPageDown);
    return 0;
}

int test_tab_and_pane_shortcuts() {
    CHECK(witty::translate_command('T', true, true) == witty::Command::NewTab);
    CHECK(witty::translate_command('W', true, true) == witty::Command::ClosePane);
    CHECK(witty::translate_command('D', true, true) == witty::Command::SplitRight);
    CHECK(witty::translate_command('E', true, true) == witty::Command::SplitDown);
    CHECK(witty::translate_command(witty::vk::TAB, true, false) == witty::Command::NextTab);
    CHECK(witty::translate_command(witty::vk::TAB, true, true) == witty::Command::PreviousTab);
    CHECK(witty::translate_command(witty::vk::OEM_CLOSE_BRACKET, true, true) == witty::Command::NextPane);
    CHECK(witty::translate_command(witty::vk::RIGHT, true, true) == witty::Command::PaneWider);
    CHECK(witty::translate_command('Z', true, true) == witty::Command::ZoomPane);
    CHECK(witty::translate_command(witty::vk::F2, true, true) == witty::Command::RenameTab);
    CHECK(witty::translate_command(witty::vk::F1, true, true) == witty::Command::ShowWelcome);
    CHECK(witty::translate_command('M', true, true) == witty::Command::MovePaneToNewTab);
    CHECK(witty::translate_command('F', true, true) == witty::Command::Search);
    CHECK(witty::translate_command('K', true, true) == witty::Command::PreviousPrompt);
    CHECK(witty::translate_command('J', true, true) == witty::Command::NextPrompt);
    CHECK(witty::translate_command('N', true, true) == witty::Command::NewWindow);
    CHECK(witty::translate_command(witty::vk::OEM_PERIOD, true, true) == witty::Command::SwapPaneWithNext);
    CHECK(witty::translate_command('L', true, true) == witty::Command::NextLayout);
    CHECK(witty::translate_command('S', true, true) == witty::Command::OpenSettings);
    CHECK(witty::translate_command(witty::vk::OEM_OPEN_BRACKET, true, true) == witty::Command::PreviousPane);
    CHECK(!witty::translate_command(witty::vk::TAB, false, false).has_value());
    return 0;
}

int test_plain_keys_are_not_commands() {
    CHECK(!witty::translate_command('C', true, false).has_value());
    CHECK(!witty::translate_command('V', false, false).has_value());
    CHECK(!witty::translate_command(witty::vk::PRIOR, false, false).has_value());
    CHECK(!witty::translate_command('X', true, true).has_value());
    return 0;
}

}  // namespace

int main() {
    int failures = test_copy_and_paste_shortcuts() + test_scroll_shortcuts() + test_tab_and_pane_shortcuts() +
                   test_plain_keys_are_not_commands();
    return failures == 0 ? 0 : 1;
}
