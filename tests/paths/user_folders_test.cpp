// MODULE: tests/paths/user_folders_test
// RESPONSIBILITY: Test own_executable_path, own_process_id, temp_directory and home_directory.
// DEPENDS ON: paths/user_folders.h
// EXPOSES: main
#include <stdlib.h>

#include <filesystem>
#include <string>

#include "check.h"
#include "paths/user_folders.h"

namespace {

int test_own_executable_is_an_existing_file() {
    std::filesystem::path path = witty::own_executable_path();
    CHECK(!path.empty());
    CHECK(std::filesystem::is_regular_file(path));
    return 0;
}

int test_own_process_id_is_not_zero() {
    CHECK(witty::own_process_id() != 0);
    return 0;
}

int test_temp_directory_is_an_existing_folder_with_a_closing_separator() {
    std::filesystem::path folder = witty::temp_directory();
    CHECK(!folder.empty());
    CHECK(std::filesystem::is_directory(folder));
    CHECK(!folder.has_filename());
    return 0;
}

int test_home_directory_follows_the_environment() {
#ifdef _WIN32
    CHECK(_wputenv_s(L"USERPROFILE", L"C:\\Users\\someone") == 0);
    CHECK(witty::home_directory() == L"C:\\Users\\someone");
    CHECK(_wputenv_s(L"USERPROFILE", L"") == 0);
#else
    CHECK(setenv("HOME", "/home/someone", 1) == 0);
    CHECK(witty::home_directory() == "/home/someone");
    CHECK(setenv("HOME", "", 1) == 0);
#endif
    CHECK(witty::home_directory().empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_own_executable_is_an_existing_file() + test_own_process_id_is_not_zero() +
                   test_temp_directory_is_an_existing_folder_with_a_closing_separator() +
                   test_home_directory_follows_the_environment();
    return failures == 0 ? 0 : 1;
}
