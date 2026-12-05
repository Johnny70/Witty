// MODULE: tests/update/http_follow_test
// RESPONSIBILITY: Test following redirects with a fake one-request function (no network).
// DEPENDS ON: update/http_follow.h, update/redirect_policy.h
// EXPOSES: main
#include <string>
#include <vector>

#include "check.h"
#include "update/http_follow.h"
#include "update/redirect_policy.h"

namespace {

struct FakeAnswer {
    int status;
    std::string location;
    std::string body;
};

// Answers with the prepared answers in order and remembers which hosts were asked.
struct FakeServer {
    std::vector<FakeAnswer> answers;
    std::vector<std::string> asked_hosts;
    bool fail_to_connect = false;

    witty::HopFunction hop() {
        return [this](const witty::HttpsUrl& url, size_t, std::string& body, witty::HopResult& result, std::string& error) {
            asked_hosts.push_back(url.host);
            if (fail_to_connect) {
                error = "fake: no connection";
                return false;
            }
            const FakeAnswer& answer = answers[asked_hosts.size() - 1 < answers.size() ? asked_hosts.size() - 1 : answers.size() - 1];
            result.status = answer.status;
            result.location = answer.location;
            body = answer.body;
            return true;
        };
    }
};

const witty::HttpsUrl kStart = {"github.com", 443, "/o/r/releases/latest/download/version.json"};

int test_returns_the_body_of_a_plain_200() {
    FakeServer server{{{200, "", "hello"}}, {}};
    std::string body;
    std::string error;
    CHECK(witty::get_following_redirects(kStart, 100, server.hop(), body, error));
    CHECK(body == "hello");
    CHECK(server.asked_hosts.size() == 1);
    return 0;
}

int test_follows_the_two_github_redirects() {
    FakeServer server{{{302, "https://github.com/o/r/releases/download/v1.0.2/witty.zip", "ignored"},
                       {302, "https://release-assets.githubusercontent.com/a?sig=1", ""},
                       {200, "", "zipdata"}},
                      {}};
    std::string body;
    std::string error;
    CHECK(witty::get_following_redirects(kStart, 100, server.hop(), body, error));
    CHECK(body == "zipdata");
    CHECK(server.asked_hosts.size() == 3);
    CHECK(server.asked_hosts[2] == "release-assets.githubusercontent.com");
    return 0;
}

int test_refuses_a_redirect_to_another_host() {
    FakeServer server{{{302, "https://evil.test/witty.zip", ""}, {200, "", "evil"}}, {}};
    std::string body;
    std::string error;
    CHECK(!witty::get_following_redirects(kStart, 100, server.hop(), body, error));
    CHECK(body.empty());
    CHECK(error.find("not on GitHub") != std::string::npos);
    CHECK(server.asked_hosts.size() == 1);
    return 0;
}

int test_refuses_a_redirect_without_a_location() {
    FakeServer server{{{302, "", ""}}, {}};
    std::string body;
    std::string error;
    CHECK(!witty::get_following_redirects(kStart, 100, server.hop(), body, error));
    return 0;
}

int test_stops_after_too_many_redirects() {
    FakeServer server{{{302, "https://github.com/loop", ""}}, {}};
    std::string body;
    std::string error;
    CHECK(!witty::get_following_redirects(kStart, 100, server.hop(), body, error));
    CHECK(error.find("redirects") != std::string::npos);
    CHECK(server.asked_hosts.size() == static_cast<size_t>(witty::kMaxRedirects) + 1);
    return 0;
}

int test_reports_other_statuses_and_connection_errors() {
    FakeServer not_found{{{404, "", "gone"}}, {}};
    std::string body;
    std::string error;
    CHECK(!witty::get_following_redirects(kStart, 100, not_found.hop(), body, error));
    CHECK(error.find("404") != std::string::npos);
    CHECK(body.empty());
    FakeServer offline{{{200, "", ""}}, {}, true};
    CHECK(!witty::get_following_redirects(kStart, 100, offline.hop(), body, error));
    CHECK(error == "fake: no connection");
    return 0;
}

}  // namespace

int main() {
    int failures = 0;
    failures += test_returns_the_body_of_a_plain_200();
    failures += test_follows_the_two_github_redirects();
    failures += test_refuses_a_redirect_to_another_host();
    failures += test_refuses_a_redirect_without_a_location();
    failures += test_stops_after_too_many_redirects();
    failures += test_reports_other_statuses_and_connection_errors();
    return failures == 0 ? 0 : 1;
}
