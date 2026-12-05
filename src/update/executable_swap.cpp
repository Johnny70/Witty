// MODULE: update/executable_swap
// RESPONSIBILITY: Implementation of install_executable and remove_previous_executable.
// DEPENDS ON: update/executable_swap.h, log/log.h
// EXPOSES: see executable_swap.h
#include "update/executable_swap.h"

#include <windows.h>

#include "log/log.h"

namespace witty {

namespace {

bool write_whole_file(const std::wstring& path, const std::string& bytes) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD written = 0;
    BOOL wrote = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
    BOOL closed = CloseHandle(file);
    return wrote != 0 && closed != 0 && written == bytes.size();
}

bool fail(const std::string& step, std::string& error) {
    error = "update install: " + step + " failed, error " + std::to_string(GetLastError());
    log_error("executable_swap", error);
    return false;
}

}  // namespace

bool install_executable(const std::wstring& exe_path, const std::string& bytes, std::string& error) {
    if (bytes.size() < 2 || bytes[0] != 'M' || bytes[1] != 'Z') {
        error = "update install: the download is not a Windows program";
        log_error("executable_swap", error);
        return false;
    }
    std::wstring new_path = exe_path + L".new";
    std::wstring old_path = exe_path + L".old";
    if (!write_whole_file(new_path, bytes)) {
        DWORD write_error = GetLastError();
        DeleteFileW(new_path.c_str());
        SetLastError(write_error);
        return fail("writing the new file", error);
    }
    if (MoveFileExW(exe_path.c_str(), old_path.c_str(), MOVEFILE_REPLACE_EXISTING) == 0) {
        DWORD move_error = GetLastError();
        DeleteFileW(new_path.c_str());
        SetLastError(move_error);
        return fail("moving the current program aside", error);
    }
    if (MoveFileExW(new_path.c_str(), exe_path.c_str(), 0) == 0) {
        DWORD move_error = GetLastError();
        if (MoveFileExW(old_path.c_str(), exe_path.c_str(), 0) == 0) {
            log_error("executable_swap", "the old program could not be put back, error " + std::to_string(GetLastError()));
        }
        DeleteFileW(new_path.c_str());
        SetLastError(move_error);
        return fail("moving the new program into place", error);
    }
    return true;
}

void remove_previous_executable(const std::wstring& exe_path) {
    std::wstring old_path = exe_path + L".old";
    if (DeleteFileW(old_path.c_str()) == 0 && GetLastError() != ERROR_FILE_NOT_FOUND) {
        log_error("executable_swap", "cannot delete the previous program, error " + std::to_string(GetLastError()));
    }
}

}  // namespace witty
