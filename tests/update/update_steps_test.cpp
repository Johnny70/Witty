// MODULE: tests/update/update_steps_test
// RESPONSIBILITY: Test the check and the verified download with a fake download function (no network).
// DEPENDS ON: update/update_steps.h, update/sha256.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "update/sha256.h"
#include "update/stored_zip.h"
#include "update/update_platform.h"
#include "update/update_steps.h"

namespace {

const std::string kManifestUrl = "https://example.com/version.json";
const std::string kProgram = "MZ-program-bytes";
const std::string kZip = witty_test::make_stored_zip(witty::kProgramEntryName, kProgram);

// A fake server: the manifest URL gives `manifest_text`, the zip URL gives kZip, anything else fails.
witty::FetchFunction fake_server(const std::string& manifest_text) {
    return [manifest_text](const witty::HttpsUrl& url, size_t, std::string& body, std::string& error) {
        if (url.path_and_query == "/version.json") {
            body = manifest_text;
            return true;
        }
        if (url.path_and_query == "/witty.zip") {
            body = kZip;
            return true;
        }
        error = "404";
        return false;
    };
}

std::string manifest_for(const std::string& version, const std::string& digest) {
    return "{\"version\":\"" + version + "\",\"url\":\"https://example.com/witty.zip\",\"sha256\":\"" + digest + "\"}";
}

int test_a_newer_version_is_offered() {
    std::string error;
    std::optional<witty::UpdateOffer> offer = witty::find_newer_version(
        kManifestUrl, "1.0.0", fake_server(manifest_for("1.0.1", witty::sha256_hex(kZip))), error);
    CHECK(offer.has_value() && offer->version == "1.0.1");
    return 0;
}

int test_same_or_older_version_gives_no_offer_and_no_error() {
    std::string error;
    witty::FetchFunction server = fake_server(manifest_for("1.0.0", witty::sha256_hex(kZip)));
    CHECK(!witty::find_newer_version(kManifestUrl, "1.0.0", server, error).has_value());
    CHECK(error.empty());
    CHECK(!witty::find_newer_version(kManifestUrl, "2.0.0", server, error).has_value());
    CHECK(error.empty());
    return 0;
}

int test_failures_give_an_error() {
    std::string error;
    CHECK(!witty::find_newer_version("http://example.com/version.json", "1.0.0", fake_server(""), error).has_value());
    CHECK(!error.empty());
    CHECK(!witty::find_newer_version("https://example.com/missing.json", "1.0.0", fake_server(""), error).has_value());
    CHECK(!error.empty());
    CHECK(!witty::find_newer_version(kManifestUrl, "1.0.0", fake_server("not json"), error).has_value());
    CHECK(!error.empty());
    return 0;
}

int test_download_is_checked_against_the_checksum() {
    std::string error;
    std::string bytes;
    witty::UpdateOffer good = {"1.0.1", "https://example.com/witty.zip", witty::sha256_hex(kZip)};
    CHECK(witty::download_verified_update(good, fake_server(""), bytes, error));
    CHECK(bytes == kProgram);
    witty::UpdateOffer tampered = {"1.0.1", "https://example.com/witty.zip", std::string(64, '0')};
    CHECK(!witty::download_verified_update(tampered, fake_server(""), bytes, error));
    CHECK(bytes.empty());
    CHECK(error.find("checksum") != std::string::npos);
    return 0;
}

int test_a_zip_without_the_program_is_refused() {
    std::string error;
    std::string bytes;
    std::string wrong_zip = witty_test::make_stored_zip("other.exe", kProgram);
    witty::FetchFunction server = [wrong_zip](const witty::HttpsUrl&, size_t, std::string& body, std::string&) {
        body = wrong_zip;
        return true;
    };
    witty::UpdateOffer offer = {"1.0.1", "https://example.com/witty.zip", witty::sha256_hex(wrong_zip)};
    CHECK(!witty::download_verified_update(offer, server, bytes, error));
    CHECK(bytes.empty() && !error.empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_a_newer_version_is_offered() + test_same_or_older_version_gives_no_offer_and_no_error() +
                   test_failures_give_an_error() + test_download_is_checked_against_the_checksum() +
                   test_a_zip_without_the_program_is_refused();
    return failures == 0 ? 0 : 1;
}
