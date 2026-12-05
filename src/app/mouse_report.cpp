// MODULE: app/mouse_report
// RESPONSIBILITY: Implementation of encode_mouse_report (X10/normal and SGR forms).
// DEPENDS ON: app/mouse_report.h
// EXPOSES: see mouse_report.h
#include "app/mouse_report.h"

namespace witty {

namespace {

constexpr int kShiftBits = 4;
constexpr int kAltBits = 8;
constexpr int kCtrlBits = 16;
constexpr int kMotionBits = 32;
constexpr int kWheelUpCode = 64;
constexpr int kWheelDownCode = 65;
constexpr int kNoButtonCode = 3;          // legacy release, and motion without a button
constexpr int kLegacyCoordinateOffset = 32;
constexpr int kLegacyMaxCoordinate = 223;  // the largest 1-based value that fits in one byte

bool is_wheel(MouseButton button) {
    return button == MouseButton::WheelUp || button == MouseButton::WheelDown;
}

int button_code(MouseButton button) {
    switch (button) {
        case MouseButton::Left: return 0;
        case MouseButton::Middle: return 1;
        case MouseButton::Right: return 2;
        case MouseButton::WheelUp: return kWheelUpCode;
        case MouseButton::WheelDown: return kWheelDownCode;
        case MouseButton::None: return kNoButtonCode;
    }
    return kNoButtonCode;
}

bool tracking_wants(const MouseReport& report, MouseTracking tracking) {
    if (tracking == MouseTracking::Off) {
        return false;
    }
    if (report.action != MouseAction::Move) {
        return true;
    }
    if (tracking == MouseTracking::Any) {
        return true;
    }
    return tracking == MouseTracking::Drag && report.button != MouseButton::None;
}

}  // namespace

std::string encode_mouse_report(const MouseReport& report, MouseTracking tracking, bool sgr) {
    if (!tracking_wants(report, tracking) || report.column < 0 || report.row < 0) {
        return std::string();
    }
    if (is_wheel(report.button) && report.action != MouseAction::Press) {
        return std::string();  // a wheel notch has no release
    }
    int code = button_code(report.button);
    bool legacy_release = report.action == MouseAction::Release && !sgr;
    if (legacy_release) {
        code = kNoButtonCode;
    }
    if (report.shift) {
        code += kShiftBits;
    }
    if (report.alt) {
        code += kAltBits;
    }
    if (report.ctrl) {
        code += kCtrlBits;
    }
    if (report.action == MouseAction::Move) {
        code += kMotionBits;
    }
    int x = report.column + 1;
    int y = report.row + 1;
    if (sgr) {
        char final_byte = report.action == MouseAction::Release ? 'm' : 'M';
        return "\x1b[<" + std::to_string(code) + ";" + std::to_string(x) + ";" + std::to_string(y) +
               final_byte;
    }
    if (x > kLegacyMaxCoordinate || y > kLegacyMaxCoordinate) {
        return std::string();
    }
    std::string bytes = "\x1b[M";
    bytes += static_cast<char>(code + kLegacyCoordinateOffset);
    bytes += static_cast<char>(x + kLegacyCoordinateOffset);
    bytes += static_cast<char>(y + kLegacyCoordinateOffset);
    return bytes;
}

}  // namespace witty
