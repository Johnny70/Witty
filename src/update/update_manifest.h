// MODULE: update/update_manifest
// RESPONSIBILITY: Read and check version.json: {"version":"1.0.1","url":"https://...","sha256":"<64 hex>"}.
// DEPENDS ON: update/https_url.h, update/version_compare.h
// EXPOSES: UpdateOffer, parse_update_manifest
#pragma once

#include <optional>
#include <string>

namespace witty {

struct UpdateOffer {
    std::string version;       // "major.minor.patch"
    std::string download_url;  // https, on the same host as the manifest
    std::string sha256;        // 64 lower case hex characters
};

// Checks the manifest text. The download address must be https and on the same host as `manifest_url`.
// On failure returns nullopt and puts the reason in `error`.
std::optional<UpdateOffer> parse_update_manifest(const std::string& text, const std::string& manifest_url,
                                                 std::string& error);

}  // namespace witty
