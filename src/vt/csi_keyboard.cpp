// MODULE: vt/csi_keyboard
// RESPONSIBILITY: Implementation of dispatch_keyboard_protocol.
// DEPENDS ON: vt/csi_keyboard.h
// EXPOSES: see csi_keyboard.h
#include "vt/csi_keyboard.h"

#include <string>

namespace witty {

bool dispatch_keyboard_protocol(Screen& screen, const CsiSequence& sequence, const ReplySink& reply) {
    if (sequence.final_byte != 'u') {
        return false;
    }
    KeyboardFlagsStack& stack = screen.keyboard_flags();
    if (sequence.private_marker == '?') {
        reply("\x1b[?" + std::to_string(stack.flags()) + "u");
    } else if (sequence.private_marker == '>') {
        stack.push(param_or(sequence, 0, 0));
    } else if (sequence.private_marker == '<') {
        stack.pop(param_or(sequence, 0, 1));
    } else if (sequence.private_marker == '=') {
        stack.set(param_or(sequence, 0, 0), param_or(sequence, 1, 1));
    } else {
        return false;
    }
    return true;
}

}  // namespace witty
