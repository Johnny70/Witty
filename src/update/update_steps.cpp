// MODULE: update/update_steps
// RESPONSIBILITY: Implementation of find_newer_version and download_verified_update.
// DEPENDS ON: update/update_steps.h, update/sha256.h, update/zip_reader.h, update/version_compare.h, log/log.h
// EXPOSES: see update_steps.h
#include "update/update_steps.h"

#include "log/log.h"
#include "update/sha256.h"
#include "update/update_platform.h"
#include "update/zip_reader.h"
#include "update/version_compare.h"

namespace witty {

namespace {

constexpr size_t kMaxManifestBytes = 16 * 1024;
constexpr size_t kMaxZipBytes = 64 * 1024 * 1024;
constexpr size_t kMaxProgramBytes = 64 * 1024 * 1024;

}  // namespace

std::optional<UpdateOffer> find_newer_version(const std::string& manifest_url, const std::string& current_version,
                                              const FetchFunction& fetch, std::string& error) {
    error.clear();
    std::optional<HttpsUrl> url = parse_https_url(manifest_url);
    std::optional<Version> current = parse_version(current_version);
    if (!url.has_value() || !current.has_value()) {
        error = "update check: the update address or the own version is invalid";
        log_error("update_steps", error);
        return std::nullopt;
    }
    std::string manifest_text;
    if (!fetch(*url, kMaxManifestBytes, manifest_text, error)) {
        return std::nullopt;
    }
    std::optional<UpdateOffer> offer = parse_update_manifest(manifest_text, manifest_url, error);
    if (!offer.has_value()) {
        log_error("update_steps", error);
        return std::nullopt;
    }
    if (!is_newer(*parse_version(offer->version), *current)) {
        return std::nullopt;
    }
    return offer;
}

bool download_verified_update(const UpdateOffer& offer, const FetchFunction& fetch, std::string& bytes,
                              std::string& error) {
    bytes.clear();
    std::optional<HttpsUrl> url = parse_https_url(offer.download_url);
    if (!url.has_value()) {
        error = "update download: the download address is invalid";
        log_error("update_steps", error);
        return false;
    }
    std::string zip;
    if (!fetch(*url, kMaxZipBytes, zip, error)) {
        return false;
    }
    if (sha256_hex(zip) != offer.sha256) {
        error = "update download: the checksum does not match, the file was not installed";
        log_error("update_steps", error);
        return false;
    }
    return extract_zip_entry(zip, kProgramEntryName, kMaxProgramBytes, bytes, error);
}

}  // namespace witty
