// MODULE: tests/update/update_manifest_test
// RESPONSIBILITY: Test reading and checking version.json.
// DEPENDS ON: update/update_manifest.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "update/update_manifest.h"

namespace {

const std::string kDigest = std::string(64, 'a');
const std::string kManifestUrl = "https://example.com/witty/version.json";

std::string manifest(const std::string& version, const std::string& url, const std::string& digest) {
    return "{\n  \"version\": \"" + version + "\",\n  \"url\": \"" + url + "\",\n  \"sha256\": \"" + digest + "\"\n}";
}

int test_reads_a_valid_manifest() {
    std::string error;
    std::optional<witty::UpdateOffer> offer = witty::parse_update_manifest(
        manifest("1.2.3", "https://example.com/witty/witty.exe", kDigest), kManifestUrl, error);
    CHECK(offer.has_value());
    CHECK(offer->version == "1.2.3");
    CHECK(offer->download_url == "https://example.com/witty/witty.exe");
    CHECK(offer->sha256 == kDigest);
    return 0;
}

int test_refuses_a_bad_version_digest_or_missing_field() {
    std::string error;
    CHECK(!witty::parse_update_manifest(manifest("one", "https://example.com/w.exe", kDigest), kManifestUrl, error).has_value());
    CHECK(!error.empty());
    CHECK(!witty::parse_update_manifest(manifest("1.0.1", "https://example.com/w.exe", "ABC"), kManifestUrl, error).has_value());
    CHECK(!witty::parse_update_manifest(manifest("1.0.1", "https://example.com/w.exe", std::string(64, 'A')), kManifestUrl, error).has_value());
    CHECK(!witty::parse_update_manifest("{}", kManifestUrl, error).has_value());
    CHECK(!witty::parse_update_manifest("", kManifestUrl, error).has_value());
    return 0;
}

int test_refuses_a_download_on_another_host_or_without_https() {
    std::string error;
    CHECK(!witty::parse_update_manifest(manifest("1.0.1", "https://evil.example.org/w.exe", kDigest), kManifestUrl, error).has_value());
    CHECK(error.find("same host") != std::string::npos);
    CHECK(!witty::parse_update_manifest(manifest("1.0.1", "http://example.com/w.exe", kDigest), kManifestUrl, error).has_value());
    return 0;
}

}  // namespace

int main() {
    int failures = test_reads_a_valid_manifest() + test_refuses_a_bad_version_digest_or_missing_field() +
                   test_refuses_a_download_on_another_host_or_without_https();
    return failures == 0 ? 0 : 1;
}
