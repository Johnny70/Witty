// MODULE: tests/update/version_compare_test
// RESPONSIBILITY: Test version parsing and comparison.
// DEPENDS ON: update/version_compare.h
// EXPOSES: main
#include "check.h"
#include "update/version_compare.h"

namespace {

int test_parses_three_numbers() {
    std::optional<witty::Version> version = witty::parse_version("1.20.3");
    CHECK(version.has_value());
    CHECK(version->major == 1 && version->minor == 20 && version->patch == 3);
    return 0;
}

int test_refuses_other_shapes() {
    CHECK(!witty::parse_version("").has_value());
    CHECK(!witty::parse_version("1.2").has_value());
    CHECK(!witty::parse_version("1.2.3.4").has_value());
    CHECK(!witty::parse_version("1.2.x").has_value());
    CHECK(!witty::parse_version("v1.2.3").has_value());
    CHECK(!witty::parse_version("1..3").has_value());
    CHECK(!witty::parse_version("1.2.12345").has_value());
    return 0;
}

int test_newer_is_decided_by_the_first_difference() {
    CHECK(witty::is_newer({1, 0, 1}, {1, 0, 0}));
    CHECK(witty::is_newer({1, 1, 0}, {1, 0, 9}));
    CHECK(witty::is_newer({2, 0, 0}, {1, 9, 9}));
    CHECK(!witty::is_newer({1, 0, 0}, {1, 0, 0}));
    CHECK(!witty::is_newer({1, 0, 9}, {1, 1, 0}));
    CHECK(!witty::is_newer({0, 9, 9}, {1, 0, 0}));
    return 0;
}

}  // namespace

int main() {
    int failures = test_parses_three_numbers() + test_refuses_other_shapes() + test_newer_is_decided_by_the_first_difference();
    return failures == 0 ? 0 : 1;
}
