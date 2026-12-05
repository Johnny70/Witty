// MODULE: tests/session/osc7_path_test
// RESPONSIBILITY: Test folder_from_osc7_path.
// DEPENDS ON: session/osc7_path.h
// EXPOSES: main
#include "check.h"
#include "session/osc7_path.h"

namespace {

int test_drive_paths_lose_the_leading_slash() {
    CHECK(witty::folder_from_osc7_path("/C:/Users/me") == "C:/Users/me");
    CHECK(witty::folder_from_osc7_path("/d:") == "d:");
    CHECK(witty::folder_from_osc7_path("C:/Users") == "C:/Users");
    return 0;
}

int test_other_paths_give_nothing() {
    CHECK(witty::folder_from_osc7_path("").empty());
    CHECK(witty::folder_from_osc7_path("/home/me").empty());
    CHECK(witty::folder_from_osc7_path("/").empty());
    CHECK(witty::folder_from_osc7_path("//server/share").empty());
    CHECK(witty::folder_from_osc7_path("/C:x").empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_drive_paths_lose_the_leading_slash() + test_other_paths_give_nothing();
    return failures == 0 ? 0 : 1;
}
