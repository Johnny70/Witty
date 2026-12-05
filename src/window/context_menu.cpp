// MODULE: window/context_menu
// RESPONSIBILITY: Implementation of the right-click menu.
// DEPENDS ON: window/context_menu.h, log/log.h
// EXPOSES: see context_menu.h
#include "window/context_menu.h"

#include <string>

#include "log/log.h"

namespace witty {

std::vector<ContextMenuEntry> context_menu_entries() {
    return {
        {L"Copy\tCtrl+Shift+C", false, Command::Copy},
        {L"Paste\tCtrl+Shift+V", false, Command::Paste},
        {L"Find\tCtrl+Shift+F", false, Command::Search},
        {L"", true, Command::Copy},
        {L"New tab\tCtrl+Shift+T", false, Command::NewTab},
        {L"Split right\tCtrl+Shift+D", false, Command::SplitRight},
        {L"Split down\tCtrl+Shift+E", false, Command::SplitDown},
        {L"", true, Command::Copy},
        {L"Welcome screen\tCtrl+Shift+F1", false, Command::ShowWelcome},
        {L"Settings\tCtrl+Shift+S", false, Command::OpenSettings},
    };
}

std::optional<Command> choose_context_menu_command(HWND owner, int screen_x, int screen_y) {
    HMENU menu = CreatePopupMenu();
    if (menu == nullptr) {
        log_error("context_menu", "cannot create the menu, error " + std::to_string(GetLastError()));
        return std::nullopt;
    }
    std::vector<ContextMenuEntry> entries = context_menu_entries();
    for (size_t index = 0; index < entries.size(); ++index) {
        UINT flags = entries[index].is_separator ? MF_SEPARATOR : MF_STRING;
        UINT_PTR identifier = index + 1;  // 0 means "nothing chosen" for TPM_RETURNCMD
        if (AppendMenuW(menu, flags, identifier, entries[index].label.c_str()) == 0) {
            log_error("context_menu", "cannot add a menu entry, error " + std::to_string(GetLastError()));
            DestroyMenu(menu);
            return std::nullopt;
        }
    }
    SetForegroundWindow(owner);  // without it the menu does not close when the user clicks elsewhere
    UINT chosen = static_cast<UINT>(
        TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, screen_x, screen_y, 0, owner, nullptr));
    DestroyMenu(menu);
    if (chosen == 0 || chosen > entries.size()) {
        return std::nullopt;
    }
    return entries[chosen - 1].command;
}

}  // namespace witty
