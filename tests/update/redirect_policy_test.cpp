// MODULE: tests/update/redirect_policy_test
// RESPONSIBILITY: Test which redirect addresses an update download accepts.
// DEPENDS ON: update/redirect_policy.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "update/redirect_policy.h"

namespace {

int test_accepts_github_hosts() {
    std::optional<witty::HttpsUrl> versioned = witty::parse_redirect_url("https://github.com/o/r/releases/download/v1.0.1/witty.zip");
    CHECK(versioned.has_value());
    CHECK(versioned->host == "github.com");
    CHECK(versioned->port == 443);
    CHECK(versioned->path_and_query == "/o/r/releases/download/v1.0.1/witty.zip");
    CHECK(witty::parse_redirect_url("https://objects.githubusercontent.com/a/b?x=1").has_value());
    CHECK(witty::parse_redirect_url("https://release-assets.githubusercontent.com/a").has_value());
    return 0;
}

int test_accepts_a_long_signed_address_with_plus_and_semicolon() {
    std::string address = "https://release-assets.githubusercontent.com/p/1?rscd=attachment%3B+filename%3Dwitty.zip&jwt=" +
                          std::string(900, 'e');
    std::optional<witty::HttpsUrl> url = witty::parse_redirect_url(address);
    CHECK(url.has_value());
    CHECK(url->path_and_query == address.substr(std::string("https://release-assets.githubusercontent.com").size()));
    return 0;
}

int test_refuses_other_hosts_and_tricks() {
    CHECK(!witty::parse_redirect_url("https://example.com/witty.zip").has_value());
    CHECK(!witty::parse_redirect_url("https://github.com.evil.test/witty.zip").has_value());
    CHECK(!witty::parse_redirect_url("https://evil.test/github.com/witty.zip").has_value());
    CHECK(!witty::parse_redirect_url("https://user@github.com/witty.zip").has_value());
    CHECK(!witty::parse_redirect_url("https://github.com:8443/witty.zip").has_value());
    CHECK(!witty::parse_redirect_url("https://github.com\\@evil.test/witty.zip").has_value());
    CHECK(!witty::parse_redirect_url("https://GITHUB.COM/witty.zip").has_value());
    return 0;
}

int test_refuses_wrong_scheme_relative_and_bad_characters() {
    CHECK(!witty::parse_redirect_url("http://github.com/witty.zip").has_value());
    CHECK(!witty::parse_redirect_url("/o/r/witty.zip").has_value());
    CHECK(!witty::parse_redirect_url("").has_value());
    CHECK(!witty::parse_redirect_url("https://github.com/a b").has_value());
    CHECK(!witty::parse_redirect_url("https://github.com/a\r\nX: y").has_value());
    CHECK(!witty::parse_redirect_url("https://github.com/a#fragment").has_value());
    CHECK(!witty::parse_redirect_url("https://github.com/" + std::string(4100, 'a')).has_value());
    return 0;
}

int test_knows_the_redirect_statuses() {
    CHECK(witty::is_redirect_status(301));
    CHECK(witty::is_redirect_status(302));
    CHECK(witty::is_redirect_status(303));
    CHECK(witty::is_redirect_status(307));
    CHECK(witty::is_redirect_status(308));
    CHECK(!witty::is_redirect_status(200));
    CHECK(!witty::is_redirect_status(304));
    CHECK(!witty::is_redirect_status(404));
    return 0;
}

}  // namespace

int main() {
    int failures = 0;
    failures += test_accepts_github_hosts();
    failures += test_accepts_a_long_signed_address_with_plus_and_semicolon();
    failures += test_refuses_other_hosts_and_tricks();
    failures += test_refuses_wrong_scheme_relative_and_bad_characters();
    failures += test_knows_the_redirect_statuses();
    return failures == 0 ? 0 : 1;
}
