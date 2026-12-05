// MODULE: ctl/console_output
// RESPONSIBILITY: Implementation of ConsoleOutput and console_columns.
// DEPENDS ON: ctl/console_output.h, text/text_encoding.h
// EXPOSES: see console_output.h
#include "ctl/console_output.h"

#include <cstdio>

#include "text/text_encoding.h"

namespace witty {

namespace {

constexpr int kFallbackColumns = 80;
constexpr size_t kUtf16PiecesChars = 8192;  // WriteConsoleW fails for very large single writes

}  // namespace

int console_columns() {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info) == 0) {
        return kFallbackColumns;
    }
    return info.srWindow.Right - info.srWindow.Left + 1;
}

ConsoleOutput::ConsoleOutput() : handle_(GetStdHandle(STD_OUTPUT_HANDLE)) {
    is_console_ = GetConsoleMode(handle_, &original_mode_) != 0;
    if (is_console_ && SetConsoleMode(handle_, original_mode_ | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING) == 0) {
        std::fprintf(stderr, "wittyctl: cannot switch the console to escape sequences (error %lu)\n", GetLastError());
    }
}

ConsoleOutput::~ConsoleOutput() {
    if (is_console_) {
        SetConsoleMode(handle_, original_mode_);
    }
}

bool ConsoleOutput::write(const std::string& utf8_text) {
    if (!is_console_) {
        DWORD written = 0;
        return WriteFile(handle_, utf8_text.data(), static_cast<DWORD>(utf8_text.size()), &written, nullptr) != 0;
    }
    std::wstring text = utf16_from_utf8(utf8_text);
    for (size_t start = 0; start < text.size(); start += kUtf16PiecesChars) {
        size_t count = text.size() - start < kUtf16PiecesChars ? text.size() - start : kUtf16PiecesChars;
        DWORD written = 0;
        if (WriteConsoleW(handle_, text.data() + start, static_cast<DWORD>(count), &written, nullptr) == 0) {
            std::fprintf(stderr, "wittyctl: writing to the console failed (error %lu)\n", GetLastError());
            return false;
        }
    }
    return true;
}

}  // namespace witty
