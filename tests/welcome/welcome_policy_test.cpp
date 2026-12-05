// MODULE: tests/welcome/welcome_policy_test
// RESPONSIBILITY: Test when the welcome screen shows and that the marker file round-trips.
// DEPENDS ON: welcome/welcome_policy.h
// EXPOSES: main
#include <filesystem>

#include "check.h"
#include "welcome/welcome_policy.h"

namespace {

std::filesystem::path temporary_marker_path() {
    return std::filesystem::temp_directory_path() / "witty-welcome-test" / "welcome-shown";
}

int test_policy_table() {
    CHECK(witty::should_show_welcome(witty::StartupScreen::Always, true));
    CHECK(witty::should_show_welcome(witty::StartupScreen::Always, false));
    CHECK(!witty::should_show_welcome(witty::StartupScreen::Never, true));
    CHECK(!witty::should_show_welcome(witty::StartupScreen::Never, false));
    CHECK(witty::should_show_welcome(witty::StartupScreen::FirstTime, false));
    CHECK(!witty::should_show_welcome(witty::StartupScreen::FirstTime, true));
    return 0;
}

int test_marker_round_trip() {
    std::filesystem::path path = temporary_marker_path();
    std::filesystem::remove_all(path.parent_path());
    CHECK(!witty::welcome_marker_exists(path));
    CHECK(witty::write_welcome_marker(path));
    CHECK(witty::welcome_marker_exists(path));
    CHECK(witty::write_welcome_marker(path));  // writing twice is fine
    std::filesystem::remove_all(path.parent_path());
    return 0;
}

int test_empty_path_is_not_shown_and_not_writable() {
    CHECK(!witty::welcome_marker_exists(std::filesystem::path()));
    CHECK(!witty::write_welcome_marker(std::filesystem::path()));
    return 0;
}

int test_marker_path_names_welcome_shown() {
    std::filesystem::path path = witty::welcome_marker_path();
    if (path.empty()) {
        return 0;  // no application data folder on this machine; the function logs that
    }
    CHECK(path.filename() == L"welcome-shown");
    return 0;
}

}  // namespace

int main() {
    int failures = test_policy_table() + test_marker_round_trip() + test_empty_path_is_not_shown_and_not_writable() +
                   test_marker_path_names_welcome_shown();
    return failures == 0 ? 0 : 1;
}
