// MODULE: tests/update/executable_swap_test
// RESPONSIBILITY: Test replacing a program file and cleaning up the previous one, in a temp folder.
// DEPENDS ON: update/executable_swap.h
// EXPOSES: main
#include <windows.h>

#include <fstream>
#include <iterator>
#include <string>

#include "check.h"
#include "update/executable_swap.h"

namespace {

std::wstring test_exe_path() {
    wchar_t temp[MAX_PATH];
    DWORD length = GetTempPathW(MAX_PATH, temp);
    return std::wstring(temp, length) + L"witty-swap-test.exe";
}

void write_text(const std::wstring& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary);
    file << text;
}

std::string read_text(const std::wstring& path) {
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

bool exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

void clean(const std::wstring& exe) {
    DeleteFileW(exe.c_str());
    DeleteFileW((exe + L".old").c_str());
    DeleteFileW((exe + L".new").c_str());
}

int test_install_replaces_the_file_and_keeps_the_old_one_aside() {
    std::wstring exe = test_exe_path();
    clean(exe);
    write_text(exe, "MZ-old");
    std::string error;
    CHECK(witty::install_executable(exe, "MZ-new", error));
    CHECK(read_text(exe) == "MZ-new");
    CHECK(read_text(exe + L".old") == "MZ-old");
    CHECK(!exists(exe + L".new"));
    witty::remove_previous_executable(exe);
    CHECK(!exists(exe + L".old"));
    clean(exe);
    return 0;
}

int test_install_refuses_bytes_that_are_not_a_program_and_changes_nothing() {
    std::wstring exe = test_exe_path();
    clean(exe);
    write_text(exe, "MZ-old");
    std::string error;
    CHECK(!witty::install_executable(exe, "<html>not found</html>", error));
    CHECK(!error.empty());
    CHECK(read_text(exe) == "MZ-old");
    CHECK(!exists(exe + L".new") && !exists(exe + L".old"));
    clean(exe);
    return 0;
}

int test_install_without_an_existing_program_fails_and_leaves_no_file() {
    std::wstring exe = test_exe_path();
    clean(exe);
    std::string error;
    CHECK(!witty::install_executable(exe, "MZ-new", error));
    CHECK(!exists(exe) && !exists(exe + L".new"));
    clean(exe);
    return 0;
}

}  // namespace

int main() {
    int failures = test_install_replaces_the_file_and_keeps_the_old_one_aside() +
                   test_install_refuses_bytes_that_are_not_a_program_and_changes_nothing() +
                   test_install_without_an_existing_program_fails_and_leaves_no_file();
    return failures == 0 ? 0 : 1;
}
