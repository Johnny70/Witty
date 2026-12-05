// MODULE: ctl/console_output
// RESPONSIBILITY: Write UTF-8 text with escape sequences to the console wittyctl runs in, and report its width.
// DEPENDS ON: Win32, text/text_encoding.h, log/log.h
// EXPOSES: console_columns, ConsoleOutput
#pragma once

#include <windows.h>

#include <string>

namespace witty {

// Width of the console window in columns; 80 when it cannot be read (output is redirected).
int console_columns();

// Switches the console to escape sequence processing for its lifetime and restores the old mode
// afterwards. Text goes out as UTF-16, so the console code page does not matter. When the output is
// redirected to a file or pipe, the UTF-8 bytes are written as they are.
class ConsoleOutput {
public:
    ConsoleOutput();
    ~ConsoleOutput();
    ConsoleOutput(const ConsoleOutput&) = delete;
    ConsoleOutput& operator=(const ConsoleOutput&) = delete;

    // False (and logged to stderr) when writing failed.
    bool write(const std::string& utf8_text);

    // True when the output is a console (not a file or pipe).
    bool is_console() const { return is_console_; }

private:
    HANDLE handle_;
    bool is_console_ = false;
    DWORD original_mode_ = 0;
};

}  // namespace witty
