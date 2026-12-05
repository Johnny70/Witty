// MODULE: tests/app/graphics_path_policy_test
// RESPONSIBILITY: Test the whitelist for file paths named in graphics commands.
// DEPENDS ON: app/graphics_path_policy.h
// EXPOSES: main
#include "app/graphics_path_policy.h"
#include "check.h"

namespace {

const std::vector<std::wstring> kRoots = {L"C:\\Users\\me\\AppData\\Local\\Temp\\", L"C:\\Users\\me"};

int test_paths_inside_the_roots_are_allowed() {
    CHECK(witty::graphics_path_allowed(L"C:\\Users\\me\\pictures\\a.png", kRoots));
    CHECK(witty::graphics_path_allowed(L"c:/users/ME/Pictures/a.png", kRoots));
    CHECK(witty::graphics_path_allowed(L"C:\\Users\\me\\AppData\\Local\\Temp\\tty-graphics-protocol-1", kRoots));
    return 0;
}

int test_paths_outside_or_tricky_are_refused() {
    CHECK(!witty::graphics_path_allowed(L"C:\\Windows\\win.ini", kRoots));
    CHECK(!witty::graphics_path_allowed(L"C:\\Users\\meddling\\a.png", kRoots));
    CHECK(!witty::graphics_path_allowed(L"C:\\Users\\me", kRoots));
    CHECK(!witty::graphics_path_allowed(L"C:\\Users\\me\\..\\other\\a.png", kRoots));
    CHECK(!witty::graphics_path_allowed(L"relative\\a.png", kRoots));
    CHECK(!witty::graphics_path_allowed(L"\\\\server\\share\\a.png", kRoots));
    CHECK(!witty::graphics_path_allowed(L"\\\\?\\C:\\Users\\me\\a.png", kRoots));
    CHECK(!witty::graphics_path_allowed(L"C:\\Users\\me\\a.png:stream", kRoots));
    CHECK(!witty::graphics_path_allowed(L"C:\\Users\\me\\*.png", kRoots));
    CHECK(!witty::graphics_path_allowed(L"C:\\Users\\me\\a.png", {}));
    return 0;
}

int test_plain_drive_paths() {
    CHECK(witty::drive_path_is_plain(L"C:\\"));
    CHECK(witty::drive_path_is_plain(L"d:/Work/My Dir"));
    CHECK(!witty::drive_path_is_plain(L"C:\\a\\..\\b"));
    CHECK(!witty::drive_path_is_plain(L"\\\\server\\share"));
    CHECK(!witty::drive_path_is_plain(L"rel\\dir"));
    CHECK(!witty::drive_path_is_plain(L"C:\\a?b"));
    return 0;
}

int test_temp_file_names() {
    CHECK(witty::graphics_temp_file_name_ok(L"C:\\Temp\\tty-graphics-protocol-abc"));
    CHECK(!witty::graphics_temp_file_name_ok(L"C:\\Temp\\secret.txt"));
    CHECK(!witty::graphics_temp_file_name_ok(L"C:\\tty-graphics-protocol\\secret.txt"));
    return 0;
}

}  // namespace

int main() {
    int failures = test_paths_inside_the_roots_are_allowed() + test_paths_outside_or_tricky_are_refused() + test_plain_drive_paths() +
                   test_temp_file_names();
    return failures == 0 ? 0 : 1;
}
