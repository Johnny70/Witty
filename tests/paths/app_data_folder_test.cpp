// MODULE: tests/paths/app_data_folder_test
// RESPONSIBILITY: Test the path of a file in the Witty application data folder.
// DEPENDS ON: paths/app_data_folder.h
// EXPOSES: main
#include <stdlib.h>

#include <filesystem>
#include <string>

#include "check.h"
#include "paths/app_data_folder.h"

namespace {

int test_file_is_inside_the_witty_folder() {
#ifdef _WIN32
    CHECK(_wputenv_s(L"APPDATA", L"C:\\Users\\someone\\AppData\\Roaming") == 0);
    CHECK(witty::app_data_file_path(L"witty.conf") == L"C:\\Users\\someone\\AppData\\Roaming\\Witty\\witty.conf");
#else
    CHECK(setenv("XDG_CONFIG_HOME", "/home/someone/.config", 1) == 0);
    CHECK(witty::app_data_file_path("witty.conf") == "/home/someone/.config/witty/witty.conf");
    CHECK(unsetenv("XDG_CONFIG_HOME") == 0);
    CHECK(setenv("HOME", "/home/someone", 1) == 0);
    CHECK(witty::app_data_file_path("witty.conf") == "/home/someone/.config/witty/witty.conf");
#endif
    return 0;
}

int test_unknown_folder_or_empty_name_gives_empty_path() {
    CHECK(witty::app_data_file_path(std::filesystem::path()).empty());
#ifdef _WIN32
    CHECK(_wputenv_s(L"APPDATA", L"") == 0);
#else
    CHECK(unsetenv("XDG_CONFIG_HOME") == 0);
    CHECK(unsetenv("HOME") == 0);
#endif
    CHECK(witty::app_data_file_path("witty.conf").empty());
    return 0;
}

int test_state_file_follows_xdg_state_home_on_linux_and_app_data_on_windows() {
#ifdef _WIN32
    CHECK(_wputenv_s(L"APPDATA", L"C:\\Users\\a\\AppData\\Roaming") == 0);
    CHECK(witty::app_state_file_path("session.txt") == witty::app_data_file_path("session.txt"));
#else
    CHECK(setenv("XDG_STATE_HOME", "/state", 1) == 0);
    CHECK(witty::app_state_file_path("session.txt") == "/state/witty/session.txt");
    CHECK(unsetenv("XDG_STATE_HOME") == 0);
    CHECK(setenv("HOME", "/home/someone", 1) == 0);
    CHECK(witty::app_state_file_path("session.txt") == "/home/someone/.local/state/witty/session.txt");
    CHECK(unsetenv("HOME") == 0);
    CHECK(witty::app_state_file_path("session.txt").empty());
#endif
    CHECK(witty::app_state_file_path(std::filesystem::path()).empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_file_is_inside_the_witty_folder() + test_unknown_folder_or_empty_name_gives_empty_path() +
                   test_state_file_follows_xdg_state_home_on_linux_and_app_data_on_windows();
    return failures == 0 ? 0 : 1;
}
