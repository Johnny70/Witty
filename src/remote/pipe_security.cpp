// MODULE: remote/pipe_security
// RESPONSIBILITY: Implementation of current_user_only_sddl.
// DEPENDS ON: remote/pipe_security.h, log/log.h
// EXPOSES: see pipe_security.h
#include "remote/pipe_security.h"

#include <windows.h>

#include <sddl.h>

#include "log/log.h"

namespace witty {

// SDDL that grants full access to the user of this process and to nobody else.
bool current_user_only_sddl(std::wstring& sddl) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        log_error("remote", "OpenProcessToken failed, error " + std::to_string(GetLastError()));
        return false;
    }
    BYTE buffer[256];
    DWORD size = 0;
    bool have_user = GetTokenInformation(token, TokenUser, buffer, sizeof(buffer), &size) != 0;
    CloseHandle(token);
    if (!have_user) {
        log_error("remote", "GetTokenInformation failed, error " + std::to_string(GetLastError()));
        return false;
    }
    wchar_t* sid_text = nullptr;
    if (!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(buffer)->User.Sid, &sid_text)) {
        log_error("remote", "ConvertSidToStringSid failed, error " + std::to_string(GetLastError()));
        return false;
    }
    sddl = std::wstring(L"D:P(A;;GA;;;") + sid_text + L")";
    LocalFree(sid_text);
    return true;
}

}  // namespace witty
