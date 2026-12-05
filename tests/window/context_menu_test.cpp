// MODULE: tests/window/context_menu_test
// RESPONSIBILITY: Test the entries of the right-click menu.
// DEPENDS ON: window/context_menu.h
// EXPOSES: main
#include "check.h"
#include "window/context_menu.h"

namespace {

bool has_command(const std::vector<witty::ContextMenuEntry>& entries, witty::Command command) {
    for (const witty::ContextMenuEntry& entry : entries) {
        if (!entry.is_separator && entry.command == command) {
            return true;
        }
    }
    return false;
}

int test_menu_offers_settings_welcome_and_clipboard() {
    std::vector<witty::ContextMenuEntry> entries = witty::context_menu_entries();
    CHECK(has_command(entries, witty::Command::OpenSettings));
    CHECK(has_command(entries, witty::Command::ShowWelcome));
    CHECK(has_command(entries, witty::Command::Copy));
    CHECK(has_command(entries, witty::Command::Paste));
    CHECK(has_command(entries, witty::Command::NewTab));
    return 0;
}

int test_labels_are_filled_and_separators_are_not_first_or_last() {
    std::vector<witty::ContextMenuEntry> entries = witty::context_menu_entries();
    CHECK(!entries.empty() && !entries.front().is_separator && !entries.back().is_separator);
    for (const witty::ContextMenuEntry& entry : entries) {
        CHECK(entry.is_separator == entry.label.empty());
    }
    return 0;
}

}  // namespace

int main() {
    int failures = test_menu_offers_settings_welcome_and_clipboard() +
                   test_labels_are_filled_and_separators_are_not_first_or_last();
    return failures == 0 ? 0 : 1;
}
