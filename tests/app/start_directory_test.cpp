// MODULE: tests/app/start_directory_test
// RESPONSIBILITY: Test the check of start folders.
// DEPENDS ON: app/start_directory.h
// EXPOSES: main
#include "app/start_directory.h"
#include "check.h"

namespace {

int test_existing_folder_is_accepted_with_backslashes() {
    CHECK(witty::checked_start_directory("C:/Windows") == L"C:\\Windows");
    CHECK(witty::checked_start_directory("C:\\Windows") == L"C:\\Windows");
    return 0;
}

int test_empty_missing_and_unsafe_paths_give_no_folder() {
    CHECK(witty::checked_start_directory("").empty());
    CHECK(witty::checked_start_directory("C:/this/folder/does/not/exist").empty());
    CHECK(witty::checked_start_directory("C:/Windows/../Windows").empty());
    CHECK(witty::checked_start_directory("relative/dir").empty());
    CHECK(witty::checked_start_directory("//server/share").empty());
    CHECK(witty::checked_start_directory("C:/Windows/notepad.exe").empty());  // a file, not a folder
    return 0;
}

}  // namespace

int main() {
    int failures = test_existing_folder_is_accepted_with_backslashes() + test_empty_missing_and_unsafe_paths_give_no_folder();
    return failures == 0 ? 0 : 1;
}
