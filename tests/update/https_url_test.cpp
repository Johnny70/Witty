// MODULE: tests/update/https_url_test
// RESPONSIBILITY: Test that only plain https addresses are accepted and split correctly.
// DEPENDS ON: update/https_url.h
// EXPOSES: main
#include "check.h"
#include "update/https_url.h"

namespace {

int test_splits_host_port_and_path() {
    std::optional<witty::HttpsUrl> url = witty::parse_https_url("https://Example.com/app/version.json?x=1");
    CHECK(url.has_value());
    CHECK(url->host == "example.com");
    CHECK(url->port == 443);
    CHECK(url->path_and_query == "/app/version.json?x=1");
    std::optional<witty::HttpsUrl> custom = witty::parse_https_url("https://example.com:8443");
    CHECK(custom.has_value() && custom->port == 8443 && custom->path_and_query == "/");
    return 0;
}

int test_refuses_other_schemes_and_odd_characters() {
    CHECK(!witty::parse_https_url("http://example.com/a").has_value());
    CHECK(!witty::parse_https_url("ftp://example.com/a").has_value());
    CHECK(!witty::parse_https_url("https://").has_value());
    CHECK(!witty::parse_https_url("https://user@example.com/a").has_value());
    CHECK(!witty::parse_https_url("https://example.com/a b").has_value());
    CHECK(!witty::parse_https_url("https://example.com:0/a").has_value());
    CHECK(!witty::parse_https_url("https://example.com:99999/a").has_value());
    CHECK(!witty::parse_https_url("https://example.com:ab/a").has_value());
    CHECK(!witty::parse_https_url("").has_value());
    return 0;
}

int test_refuses_too_long_addresses() {
    CHECK(!witty::parse_https_url("https://example.com/" + std::string(200, 'a')).has_value());
    return 0;
}

}  // namespace

int main() {
    int failures = test_splits_host_port_and_path() + test_refuses_other_schemes_and_odd_characters() +
                   test_refuses_too_long_addresses();
    return failures == 0 ? 0 : 1;
}
