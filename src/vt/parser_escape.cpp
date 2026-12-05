// MODULE: vt/parser_escape
// RESPONSIBILITY: Parser handling of C0 controls and two-byte ESC sequences.
// DEPENDS ON: vt/parser.h, vt/control_codes.h
// EXPOSES: see parser.h (execute_control, feed_escape)
#include "vt/control_codes.h"
#include "vt/parser.h"

namespace witty {

void Parser::execute_control(std::uint8_t byte) {
    switch (byte) {
        case kBell: screen_.ring_bell(); break;
        case 0x08: screen_.backspace(); break;
        case 0x09: screen_.tab(); break;
        case 0x0A:
        case 0x0B:
        case 0x0C: screen_.line_feed(); break;
        case 0x0D: screen_.carriage_return(); break;
        default: break;  // other C0 controls have no screen effect
    }
}

void Parser::feed_escape(std::uint8_t byte) {
    state_ = State::Ground;
    switch (byte) {
        case '[': start_csi(); break;
        case ']':
        case 'P':
        case 'X':
        case '^':
        case '_':
            state_ = State::String;
            string_is_osc_ = byte == ']';
            string_is_apc_ = byte == '_' || string_is_osc_;
            apc_overflowed_ = false;
            apc_text_.clear();
            break;
        case 'M': screen_.reverse_index(); break;
        case 'D': screen_.line_feed(); break;
        case 'E':
            screen_.carriage_return();
            screen_.line_feed();
            break;
        case 'H': screen_.set_tab_stop(); break;
        case '=': screen_.set_application_keypad(true); break;
        case '>': screen_.set_application_keypad(false); break;
        case 'c': screen_.reset(); break;
        case '7': screen_.save_cursor(); break;
        case '8': screen_.restore_cursor(); break;
        case '(':
        case ')':
        case '*':
        case '+': state_ = State::EscapeIntermediate; break;
        case kEscape: state_ = State::Escape; break;
        default: break;
    }
}

}  // namespace witty
