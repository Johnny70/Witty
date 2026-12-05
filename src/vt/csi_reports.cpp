// MODULE: vt/csi_reports
// RESPONSIBILITY: Implementation of the terminal status and identification replies.
// DEPENDS ON: vt/csi_reports.h
// EXPOSES: see csi_reports.h
#include "vt/csi_reports.h"

#include <string>

namespace witty {

namespace {

constexpr const char* kPrimaryDeviceAttributes = "\x1b[?1;0c";
constexpr const char* kSecondaryDeviceAttributes = "\x1b[>1;10;0c";  // VT220 class, firmware 10
constexpr const char* kStatusOk = "\x1b[0n";
constexpr const char* kPrinterNotPresent = "\x1b[?13n";

int reported_row(const Screen& screen) {
    int row = screen.modes().origin ? screen.cursor_row() - screen.scroll_top() : screen.cursor_row();
    return row + 1;
}

std::string cursor_position(const Screen& screen, bool with_page) {
    std::string text = std::string("\x1b[") + (with_page ? "?" : "") +
                       std::to_string(reported_row(screen)) + ";" +
                       std::to_string(screen.cursor_column() + 1) + (with_page ? ";1R" : "R");
    return text;
}

bool report_standard(const Screen& screen, const CsiSequence& sequence, const ReplySink& reply) {
    int parameter = param_or(sequence, 0, 0);
    if (sequence.final_byte == 'n') {
        if (parameter == 5) {
            reply(kStatusOk);
        } else if (parameter == 6) {
            reply(cursor_position(screen, false));
        }
        return true;
    }
    if (sequence.final_byte == 'c') {
        if (parameter == 0) {
            reply(kPrimaryDeviceAttributes);
        }
        return true;
    }
    return false;
}

bool report_private(const Screen& screen, const CsiSequence& sequence, const ReplySink& reply) {
    if (sequence.final_byte != 'n') {
        return false;
    }
    int parameter = param_or(sequence, 0, 0);
    if (parameter == 6) {
        reply(cursor_position(screen, true));
    } else if (parameter == 15) {
        reply(kPrinterNotPresent);
    }
    return true;
}

bool report_greater_than(const CsiSequence& sequence, const ReplySink& reply) {
    int parameter = param_or(sequence, 0, 0);
    if (sequence.final_byte == 'c') {
        if (parameter == 0) {
            reply(kSecondaryDeviceAttributes);
        }
        return true;
    }
    if (sequence.final_byte == 'q') {
        if (parameter == 0) {
            reply(std::string("\x1bP>|") + kTerminalVersionName + "\x1b\\");
        }
        return true;
    }
    return false;
}

}  // namespace

bool dispatch_report(const Screen& screen, const CsiSequence& sequence, const ReplySink& reply) {
    if (sequence.intermediate != 0) {
        return false;
    }
    if (sequence.private_marker == 0) {
        return report_standard(screen, sequence, reply);
    }
    if (sequence.private_marker == '?') {
        return report_private(screen, sequence, reply);
    }
    if (sequence.private_marker == '>') {
        return report_greater_than(sequence, reply);
    }
    return false;
}

}  // namespace witty
