// MODULE: tests/remote/pipe_security_test
// RESPONSIBILITY: Test that the pipe access rule grants exactly one entry: the current user.
// DEPENDS ON: remote/pipe_security.h, Win32
// EXPOSES: main
#include <windows.h>

#include <sddl.h>

#include <string>

#include "check.h"
#include "remote/pipe_security.h"

namespace {

bool current_user_sid(std::string& sid_bytes) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        return false;
    }
    BYTE buffer[256];
    DWORD size = 0;
    bool ok = GetTokenInformation(token, TokenUser, buffer, sizeof(buffer), &size) != 0;
    CloseHandle(token);
    if (ok) {
        PSID sid = reinterpret_cast<TOKEN_USER*>(buffer)->User.Sid;
        sid_bytes.assign(reinterpret_cast<char*>(sid), GetLengthSid(sid));
    }
    return ok;
}

int test_rule_has_one_entry_for_the_current_user_and_is_protected() {
    std::wstring sddl;
    CHECK(witty::current_user_only_sddl(sddl));
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    CHECK(ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr));

    SECURITY_DESCRIPTOR_CONTROL control = 0;
    DWORD revision = 0;
    CHECK(GetSecurityDescriptorControl(descriptor, &control, &revision));
    CHECK((control & SE_DACL_PROTECTED) != 0);  // no inherited entries

    BOOL present = FALSE;
    BOOL defaulted = FALSE;
    PACL dacl = nullptr;
    CHECK(GetSecurityDescriptorDacl(descriptor, &present, &dacl, &defaulted));
    CHECK(present && dacl != nullptr && dacl->AceCount == 1);

    void* entry = nullptr;
    CHECK(GetAce(dacl, 0, &entry));
    ACCESS_ALLOWED_ACE* allowed = static_cast<ACCESS_ALLOWED_ACE*>(entry);
    CHECK(allowed->Header.AceType == ACCESS_ALLOWED_ACE_TYPE);
    std::string user;
    CHECK(current_user_sid(user));
    CHECK(EqualSid(reinterpret_cast<PSID>(&allowed->SidStart), reinterpret_cast<PSID>(user.data())));
    LocalFree(descriptor);
    return 0;
}

}  // namespace

int main() { return test_rule_has_one_entry_for_the_current_user_and_is_protected(); }
