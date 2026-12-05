// MODULE: pty/conpty
// RESPONSIBILITY: Implementation of ConPty.
// DEPENDS ON: pty/conpty.h, log/log.h, text/text_encoding.h
// EXPOSES: see conpty.h
#include "pty/conpty.h"

#include <vector>

#include "log/log.h"
#include "text/text_encoding.h"

namespace witty {

namespace {

void close_handle(HANDLE& handle) {
    if (handle != nullptr) {
        CloseHandle(handle);
        handle = nullptr;
    }
}

bool is_valid_size(int columns, int rows) {
    return columns > 0 && rows > 0 && columns <= 32767 && rows <= 32767;
}

}  // namespace

ConPty::~ConPty() { close(); }

const std::string& ConPty::last_error() const { return last_error_; }

bool ConPty::fail(const std::string& step) {
    last_error_ = step + " failed (win32 error " + std::to_string(GetLastError()) + ")";
    log_error("pty", last_error_);
    close();
    return false;
}

bool ConPty::create_console(int columns, int rows) {
    HANDLE input_read = nullptr;
    HANDLE output_write = nullptr;
    if (!CreatePipe(&input_read, &input_write_, nullptr, 0)) {
        return fail("CreatePipe(input)");
    }
    if (!CreatePipe(&output_read_, &output_write, nullptr, 0)) {
        CloseHandle(input_read);
        return fail("CreatePipe(output)");
    }
    COORD size = {static_cast<SHORT>(columns), static_cast<SHORT>(rows)};
    HRESULT result = CreatePseudoConsole(size, input_read, output_write, 0, &pseudo_console_);
    CloseHandle(input_read);
    CloseHandle(output_write);
    if (FAILED(result)) {
        SetLastError(static_cast<DWORD>(result));
        return fail("CreatePseudoConsole");
    }
    return true;
}

bool ConPty::spawn_process(const std::wstring& command_line, const std::wstring& working_directory) {
    STARTUPINFOEXW startup_info = {};
    startup_info.StartupInfo.cb = sizeof(startup_info);
    // Null standard handles make the child use the pseudo console even when this process
    // itself has redirected stdio (for example under a test runner).
    startup_info.StartupInfo.dwFlags = STARTF_USESTDHANDLES;

    SIZE_T attribute_bytes = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attribute_bytes);
    std::vector<char> attribute_storage(attribute_bytes);
    startup_info.lpAttributeList =
        reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attribute_storage.data());
    if (!InitializeProcThreadAttributeList(startup_info.lpAttributeList, 1, 0, &attribute_bytes)) {
        return fail("InitializeProcThreadAttributeList");
    }
    if (!UpdateProcThreadAttribute(startup_info.lpAttributeList, 0,
                                   PROC_THREAD_ATTRIBUTE_PSEUDOCONSOLE, pseudo_console_,
                                   sizeof(HPCON), nullptr, nullptr)) {
        DeleteProcThreadAttributeList(startup_info.lpAttributeList);
        return fail("UpdateProcThreadAttribute");
    }

    std::wstring mutable_command = command_line;
    PROCESS_INFORMATION process_info = {};
    BOOL created = CreateProcessW(nullptr, mutable_command.data(), nullptr, nullptr, FALSE,
                                  EXTENDED_STARTUPINFO_PRESENT, nullptr,
                                  working_directory.empty() ? nullptr : working_directory.c_str(),
                                  &startup_info.StartupInfo, &process_info);
    DeleteProcThreadAttributeList(startup_info.lpAttributeList);
    if (!created) {
        return fail("CreateProcessW");
    }
    CloseHandle(process_info.hThread);
    process_ = process_info.hProcess;
    return true;
}

bool ConPty::start(const PtyConfig& config) {
    if (pseudo_console_ != nullptr) {
        last_error_ = "start called on a running Pty";
        log_error("pty", last_error_);
        return false;
    }
    if (!is_valid_size(config.columns, config.rows) || config.command_line.empty()) {
        last_error_ = "invalid PtyConfig: size must be 1..32767 and command_line non-empty";
        log_error("pty", last_error_);
        return false;
    }
    last_error_.clear();
    return create_console(config.columns, config.rows) && spawn_process(utf16_from_utf8(config.command_line), utf16_from_utf8(config.working_directory));
}

bool ConPty::write(const std::string& bytes) {
    if (input_write_ == nullptr) {
        return false;
    }
    DWORD written = 0;
    if (!WriteFile(input_write_, bytes.data(), static_cast<DWORD>(bytes.size()), &written,
                   nullptr)) {
        log_error("pty", "WriteFile failed (win32 error " + std::to_string(GetLastError()) + ")");
        return false;
    }
    return true;
}

int ConPty::read(char* buffer, int capacity) {
    if (output_read_ == nullptr || buffer == nullptr || capacity <= 0) {
        return -1;
    }
    DWORD received = 0;
    if (ReadFile(output_read_, buffer, static_cast<DWORD>(capacity), &received, nullptr)) {
        return static_cast<int>(received);
    }
    DWORD error = GetLastError();
    if (error == ERROR_BROKEN_PIPE) {
        return 0;
    }
    log_error("pty", "ReadFile failed (win32 error " + std::to_string(error) + ")");
    return -1;
}

bool ConPty::resize(int columns, int rows) {
    if (pseudo_console_ == nullptr || !is_valid_size(columns, rows)) {
        return false;
    }
    COORD size = {static_cast<SHORT>(columns), static_cast<SHORT>(rows)};
    HRESULT result = ResizePseudoConsole(pseudo_console_, size);
    if (FAILED(result)) {
        log_error("pty", "ResizePseudoConsole failed (hresult " + std::to_string(result) + ")");
        return false;
    }
    return true;
}

bool ConPty::wait_for_process_exit(unsigned timeout_milliseconds) {
    if (process_ == nullptr) {
        return false;
    }
    return WaitForSingleObject(process_, timeout_milliseconds) == WAIT_OBJECT_0;
}

void ConPty::disconnect() {
    if (pseudo_console_ != nullptr) {
        ClosePseudoConsole(pseudo_console_);
        pseudo_console_ = nullptr;
    }
}

void ConPty::close() {
    disconnect();
    close_handle(input_write_);
    close_handle(output_read_);
    close_handle(process_);
}

}  // namespace witty
