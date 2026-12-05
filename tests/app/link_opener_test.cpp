// MODULE: tests/app/link_opener_test
// RESPONSIBILITY: Test the whitelist of hyperlink targets (nothing is opened).
// DEPENDS ON: app/link_opener.h
// EXPOSES: main
#include "app/link_opener.h"
#include "check.h"

namespace {

int test_web_and_mail_links_are_allowed() {
    CHECK(witty::is_openable_link("http://example.com"));
    CHECK(witty::is_openable_link("https://example.com/a?b=c#d"));
    CHECK(witty::is_openable_link("HTTPS://EXAMPLE.COM"));
    CHECK(witty::is_openable_link("mailto:someone@example.com"));
    return 0;
}

int test_other_targets_are_refused() {
    CHECK(!witty::is_openable_link(""));
    CHECK(!witty::is_openable_link("https://"));
    CHECK(!witty::is_openable_link("file:///C:/Windows/System32/cmd.exe"));
    CHECK(!witty::is_openable_link("C:\\Windows\\System32\\cmd.exe"));
    CHECK(!witty::is_openable_link("ms-msdt:/id PCWDiagnostic"));
    CHECK(!witty::is_openable_link("javascript:alert(1)"));
    CHECK(!witty::is_openable_link("ftp://example.com"));
    return 0;
}

int test_spaces_and_control_characters_are_refused() {
    CHECK(!witty::is_openable_link("https://example.com/a b"));
    CHECK(!witty::is_openable_link(std::string("https://example.com/\x01")));
    CHECK(!witty::is_openable_link("https://example.com/\n--calc"));
    return 0;
}

}  // namespace

int main() {
    int failures = test_web_and_mail_links_are_allowed() + test_other_targets_are_refused() +
                   test_spaces_and_control_characters_are_refused();
    return failures == 0 ? 0 : 1;
}
