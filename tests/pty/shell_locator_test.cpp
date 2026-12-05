// MODULE: tests/pty/shell_locator_test
// RESPONSIBILITY: Test whitelisted shell lookup.
// DEPENDS ON: pty/shell_locator.h
// EXPOSES: main
#include <windows.h>

#include <string>

#include "check.h"
#include "pty/shell_locator.h"

namespace {

const wchar_t kMissingFile[] = L"C:\\witty_test_missing_directory\\missing.exe";

std::wstring windows_directory() {
    wchar_t buffer[MAX_PATH];
    UINT length = GetWindowsDirectoryW(buffer, MAX_PATH);
    return std::wstring(buffer, length);
}

int test_first_existing_file_skips_missing_entries() {
    std::wstring existing = windows_directory() + L"\\System32\\cmd.exe";
    std::wstring found = witty::first_existing_file({kMissingFile, existing});
    CHECK(found == existing);
    return 0;
}

int test_no_candidate_gives_empty() {
    CHECK(witty::first_existing_file({}).empty());
    CHECK(witty::first_existing_file({kMissingFile}).empty());
    return 0;
}

int test_directory_is_not_a_file() {
    CHECK(witty::first_existing_file({windows_directory()}).empty());
    return 0;
}

int test_default_shell_command_is_quoted_with_flag() {
    std::wstring command = witty::find_default_shell_command();
    CHECK(!command.empty());
    CHECK(command.front() == L'"');
    CHECK(command.find(L"\" -NoLogo") != std::wstring::npos);
    return 0;
}

int test_folder_report_is_one_quoted_argument_safe_for_cmd() {
    std::wstring command = witty::find_default_shell_command();
    const std::wstring marker = L" -NoExit -Command \"";
    size_t start = command.find(marker);
    CHECK(start != std::wstring::npos);
    std::wstring script = command.substr(start + marker.size());
    CHECK(script.back() == L'"');
    script.pop_back();
    CHECK(script.find_first_of(L"\"&^%!|<>") == std::wstring::npos);
    CHECK(script.find(L"]7;") != std::wstring::npos);
    return 0;
}

}  // namespace

int main() {
    int failures = test_first_existing_file_skips_missing_entries() +
                   test_no_candidate_gives_empty() + test_directory_is_not_a_file() +
                   test_default_shell_command_is_quoted_with_flag() + test_folder_report_is_one_quoted_argument_safe_for_cmd();
    return failures == 0 ? 0 : 1;
}
