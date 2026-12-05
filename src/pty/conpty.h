// MODULE: pty/conpty
// RESPONSIBILITY: Pty on a Windows pseudo console (ConPTY).
// DEPENDS ON: pty/pty.h, Win32 ConPTY API, log/log.h
// EXPOSES: ConPty
#pragma once

#include <windows.h>

#include <string>

#include "pty/pty.h"

namespace witty {

class ConPty final : public Pty {
public:
    ConPty() = default;
    ~ConPty() override;
    ConPty(const ConPty&) = delete;
    ConPty& operator=(const ConPty&) = delete;

    bool start(const PtyConfig& config) override;
    bool write(const std::string& bytes) override;
    int read(char* buffer, int capacity) override;
    bool resize(int columns, int rows) override;
    void disconnect() override;
    bool wait_for_process_exit(unsigned timeout_milliseconds) override;
    void close() override;
    const std::string& last_error() const override;

private:
    bool fail(const std::string& step);
    bool create_console(int columns, int rows);
    bool spawn_process(const std::wstring& command_line, const std::wstring& working_directory);

    HPCON pseudo_console_ = nullptr;
    HANDLE input_write_ = nullptr;
    HANDLE output_read_ = nullptr;
    HANDLE process_ = nullptr;
    std::string last_error_;
};

}  // namespace witty
