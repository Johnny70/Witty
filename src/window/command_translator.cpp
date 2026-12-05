// MODULE: window/command_translator
// RESPONSIBILITY: Implementation of translate_command.
// DEPENDS ON: window/virtual_keys.h, window/command_translator.h, window/key_binding.h
// EXPOSES: see command_translator.h
#include "window/command_translator.h"
#include "window/virtual_keys.h"

namespace witty {

std::optional<Command> translate_command(unsigned virtual_key, bool ctrl_down, bool shift_down,
                                         const std::vector<KeyBinding>& bindings) {
    for (auto binding = bindings.rbegin(); binding != bindings.rend(); ++binding) {
        if (binding->virtual_key == virtual_key && binding->ctrl == ctrl_down && binding->shift == shift_down) {
            return binding->command;
        }
    }
    return translate_command(virtual_key, ctrl_down, shift_down);
}

std::optional<Command> translate_command(unsigned virtual_key, bool ctrl_down, bool shift_down) {
    if (ctrl_down && shift_down) {
        switch (virtual_key) {
            case 'C': return Command::Copy;
            case 'V': return Command::Paste;
            case 'T': return Command::NewTab;
            case 'W': return Command::ClosePane;
            case 'D': return Command::SplitRight;
            case 'E': return Command::SplitDown;
            case vk::TAB: return Command::PreviousTab;
            case vk::OEM_CLOSE_BRACKET: return Command::NextPane;      // ]
            case vk::OEM_OPEN_BRACKET: return Command::PreviousPane;  // [
            case vk::RIGHT: return Command::PaneWider;
            case vk::LEFT: return Command::PaneNarrower;
            case vk::DOWN: return Command::PaneTaller;
            case vk::UP: return Command::PaneShorter;
            case 'Z': return Command::ZoomPane;
            case vk::F2: return Command::RenameTab;
            case vk::F1: return Command::ShowWelcome;
            case 'M': return Command::MovePaneToNewTab;
            case 'N': return Command::NewWindow;
            case 'F': return Command::Search;
            case 'K': return Command::PreviousPrompt;
            case 'J': return Command::NextPrompt;
            case vk::OEM_COMMA: return Command::SwapPaneWithPrevious;
            case 'L': return Command::NextLayout;
            case 'S': return Command::OpenSettings;
            case vk::OEM_PERIOD: return Command::SwapPaneWithNext;
            default: return std::nullopt;
        }
    }
    if (ctrl_down && virtual_key == vk::TAB) {
        return Command::NextTab;
    }
    if (shift_down && !ctrl_down) {
        if (virtual_key == vk::INSERT) {
            return Command::Paste;
        }
        if (virtual_key == vk::PRIOR) {
            return Command::ScrollPageUp;
        }
        if (virtual_key == vk::NEXT) {
            return Command::ScrollPageDown;
        }
    }
    return std::nullopt;
}

}  // namespace witty
