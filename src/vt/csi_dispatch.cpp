// MODULE: vt/csi_dispatch
// RESPONSIBILITY: Implementation of CSI sequence execution.
// DEPENDS ON: vt/csi_dispatch.h, vt/sgr.h
// EXPOSES: see csi_dispatch.h
#include "vt/csi_dispatch.h"
#include "vt/csi_keyboard.h"

#include "vt/csi_reports.h"
#include "vt/sgr.h"

namespace witty {

namespace {

void dispatch_cursor_movement(Screen& screen, const CsiSequence& sequence) {
    int count = count_param(sequence, 0);
    switch (sequence.final_byte) {
        case 'A': screen.move_cursor_by(-count, 0); break;
        case 'B': screen.move_cursor_by(count, 0); break;
        case 'C': screen.move_cursor_by(0, count); break;
        case 'D': screen.move_cursor_by(0, -count); break;
        case 'E':
            screen.move_cursor_by(count, 0);
            screen.carriage_return();
            break;
        case 'F':
            screen.move_cursor_by(-count, 0);
            screen.carriage_return();
            break;
        case 'G': screen.move_cursor_to(screen.cursor_row(), count - 1); break;
        case 'd': screen.move_cursor_to_origin_relative(count - 1, screen.cursor_column()); break;
        case 'H':
        case 'f':
            screen.move_cursor_to_origin_relative(count_param(sequence, 0) - 1,
                                                  count_param(sequence, 1) - 1);
            break;
        default: break;
    }
}

void dispatch_editing(Screen& screen, const CsiSequence& sequence) {
    switch (sequence.final_byte) {
        case 'J': screen.erase_display(param_or(sequence, 0, 0)); break;
        case 'K': screen.erase_line(param_or(sequence, 0, 0)); break;
        case 'X': screen.erase_characters(count_param(sequence, 0)); break;
        case '@': screen.insert_characters(count_param(sequence, 0)); break;
        case 'P': screen.delete_characters(count_param(sequence, 0)); break;
        case 'L': screen.insert_lines(count_param(sequence, 0)); break;
        case 'M': screen.delete_lines(count_param(sequence, 0)); break;
        case 'S': screen.scroll_up(count_param(sequence, 0)); break;
        case 'T': screen.scroll_down(count_param(sequence, 0)); break;
        default: break;
    }
}

void dispatch_scroll_region(Screen& screen, const CsiSequence& sequence) {
    int top = count_param(sequence, 0) - 1;
    int bottom_param = param_or(sequence, 1, 0);
    int bottom = (bottom_param <= 0 ? screen.rows() : bottom_param) - 1;
    if (screen.set_scroll_region(top, bottom)) {
        screen.move_cursor_to_origin_relative(0, 0);
    }
}

void dispatch_tabs_and_repeat(Screen& screen, const CsiSequence& sequence) {
    switch (sequence.final_byte) {
        case 'I': screen.tab_forward(count_param(sequence, 0)); break;
        case 'Z': screen.tab_backward(count_param(sequence, 0)); break;
        case 'g': screen.clear_tab_stops(param_or(sequence, 0, 0)); break;
        case 'b': screen.repeat_last_character(count_param(sequence, 0)); break;
        default: break;
    }
}

// DECSCUSR (CSI Ps SP q): 0 the cursor from the config, 1 blinking block, 2 block, 3 blinking
// underline, 4 underline, 5 blinking bar, 6 bar. Other values are ignored.
void dispatch_cursor_style(Screen& screen, const CsiSequence& sequence) {
    int style = param_or(sequence, 0, 0);
    if (style < 0 || style > 6) {
        return;
    }
    if (style == 0) {
        screen.use_default_cursor();
        return;
    }
    if (style <= 2) {
        screen.set_cursor_shape(CursorShape::Block);
    } else if (style <= 4) {
        screen.set_cursor_shape(CursorShape::Underline);
    } else {
        screen.set_cursor_shape(CursorShape::Bar);
    }
    screen.set_cursor_blink(style % 2 == 1);
}

void set_alternate_screen(Screen& screen, bool enable) {
    if (enable) {
        screen.enter_alternate_screen();
    } else {
        screen.leave_alternate_screen();
    }
}

void dispatch_private_mode(Screen& screen, const CsiSequence& sequence) {
    if (sequence.final_byte != 'h' && sequence.final_byte != 'l') {
        return;
    }
    for (int mode : sequence.params) {
        if (mode == 1) {
            screen.set_application_cursor_keys(sequence.final_byte == 'h');
        } else if (mode == 25) {
            screen.set_cursor_visible(sequence.final_byte == 'h');
        } else if (mode == 2004) {
            screen.set_bracketed_paste(sequence.final_byte == 'h');
        } else if (mode == 7) {
            screen.set_autowrap(sequence.final_byte == 'h');
        } else if (mode == 6) {
            screen.set_origin_mode(sequence.final_byte == 'h');
        } else if (mode == 12) {
            screen.set_cursor_blink(sequence.final_byte == 'h');
        } else if (mode == 1004) {
            screen.set_focus_reporting(sequence.final_byte == 'h');
        } else if (mode == 1000) {
            screen.set_mouse_tracking(MouseTracking::Press, sequence.final_byte == 'h');
        } else if (mode == 1002) {
            screen.set_mouse_tracking(MouseTracking::Drag, sequence.final_byte == 'h');
        } else if (mode == 1003) {
            screen.set_mouse_tracking(MouseTracking::Any, sequence.final_byte == 'h');
        } else if (mode == 1006) {
            screen.set_mouse_sgr(sequence.final_byte == 'h');
        } else if (mode == 2026) {
            screen.set_synchronized_output(sequence.final_byte == 'h');
        } else if (mode == 47 || mode == 1047) {
            set_alternate_screen(screen, sequence.final_byte == 'h');
        } else if (mode == 1048) {
            if (sequence.final_byte == 'h') {
                screen.save_cursor();
            } else {
                screen.restore_cursor();
            }
        } else if (mode == 1049) {
            if (sequence.final_byte == 'h') {
                screen.save_cursor();
                screen.enter_alternate_screen();
            } else {
                screen.leave_alternate_screen();
                screen.restore_cursor();
            }
        }
    }
}

void dispatch_standard(Screen& screen, const CsiSequence& sequence) {
    char final_byte = sequence.final_byte;
    if (final_byte == 'm') {
        Style style = screen.style();
        apply_sgr(style, sequence.params, sequence.after_colon, screen.theme().ansi);
        screen.set_style(style);
    } else if (final_byte == 'r') {
        dispatch_scroll_region(screen, sequence);
    } else if (final_byte == 's') {
        screen.save_cursor();
    } else if (final_byte == 'u') {
        screen.restore_cursor();
    } else {
        dispatch_cursor_movement(screen, sequence);
        dispatch_editing(screen, sequence);
        dispatch_tabs_and_repeat(screen, sequence);
    }
}

}  // namespace

void dispatch_csi(Screen& screen, const CsiSequence& sequence, const ReplySink& reply) {
    if (sequence.intermediate == ' ' && sequence.private_marker == 0 && sequence.final_byte == 'q') {
        dispatch_cursor_style(screen, sequence);
        return;
    }
    if (sequence.intermediate != 0) {
        return;
    }
    if (dispatch_keyboard_protocol(screen, sequence, reply)) {
        return;
    }
    if (dispatch_report(screen, sequence, reply)) {
        return;
    }
    if (sequence.private_marker == 0) {
        dispatch_standard(screen, sequence);
    } else if (sequence.private_marker == '?') {
        dispatch_private_mode(screen, sequence);
    }
}

}  // namespace witty
