// MODULE: ctl/usage_locator
// RESPONSIBILITY: Implementation of find_usage_window_row.
// DEPENDS ON: ctl/usage_locator.h, log/log.h
// EXPOSES: see usage_locator.h
#include "ctl/usage_locator.h"

#include <string>

#include "log/log.h"

namespace witty {

namespace {

constexpr DWORD kLabelLength = 3;

// The three characters at (column, buffer_row), or "" when they cannot be read.
std::wstring label_at(HANDLE output, int column, int buffer_row) {
    wchar_t label[kLabelLength];
    DWORD read = 0;
    COORD start = {static_cast<SHORT>(column), static_cast<SHORT>(buffer_row)};
    if (ReadConsoleOutputCharacterW(output, label, kLabelLength, start, &read) == 0 || read != kLabelLength) {
        return L"";
    }
    return std::wstring(label, kLabelLength);
}

}  // namespace

std::optional<int> find_usage_window_row(HANDLE output, int column) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(output, &info) == 0) {
        log_error("usage_locator", "cannot read the console size, error " + std::to_string(GetLastError()));
        return std::nullopt;
    }
    int last_first_row = info.srWindow.Bottom - 2;  // the GPU row must fit below the CPU row
    for (int buffer_row = info.srWindow.Top; buffer_row <= last_first_row; ++buffer_row) {
        if (label_at(output, column, buffer_row) == L"CPU" && label_at(output, column, buffer_row + 1) == L"RAM" &&
            label_at(output, column, buffer_row + 2) == L"GPU") {
            return buffer_row - info.srWindow.Top;
        }
    }
    return std::nullopt;
}

}  // namespace witty
