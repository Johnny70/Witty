// MODULE: update/update_manifest
// RESPONSIBILITY: Implementation of parse_update_manifest.
// DEPENDS ON: update/update_manifest.h, update/https_url.h, update/version_compare.h
// EXPOSES: see update_manifest.h
#include "update/update_manifest.h"

#include <cctype>

#include "update/https_url.h"
#include "update/version_compare.h"

namespace witty {

namespace {

constexpr size_t kSha256HexLength = 64;

// Value of a string field such as "version":"1.0.1". Empty when missing or when the value has an escape.
std::string read_string_field(const std::string& text, const std::string& key) {
    std::string quoted_key = "\"" + key + "\"";
    size_t key_position = text.find(quoted_key);
    if (key_position == std::string::npos) {
        return "";
    }
    size_t position = key_position + quoted_key.size();
    while (position < text.size() && std::isspace(static_cast<unsigned char>(text[position])) != 0) {
        ++position;
    }
    if (position >= text.size() || text[position] != ':') {
        return "";
    }
    ++position;
    while (position < text.size() && std::isspace(static_cast<unsigned char>(text[position])) != 0) {
        ++position;
    }
    if (position >= text.size() || text[position] != '"') {
        return "";
    }
    size_t value_end = text.find('"', position + 1);
    if (value_end == std::string::npos) {
        return "";
    }
    std::string value = text.substr(position + 1, value_end - position - 1);
    return value.find('\\') == std::string::npos ? value : "";
}

bool is_lower_hex_digest(const std::string& text) {
    if (text.size() != kSha256HexLength) {
        return false;
    }
    for (char character : text) {
        bool hex = (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
        if (!hex) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::optional<UpdateOffer> parse_update_manifest(const std::string& text, const std::string& manifest_url,
                                                 std::string& error) {
    UpdateOffer offer;
    offer.version = read_string_field(text, "version");
    offer.download_url = read_string_field(text, "url");
    offer.sha256 = read_string_field(text, "sha256");
    if (!parse_version(offer.version).has_value()) {
        error = "manifest: version is missing or not major.minor.patch";
        return std::nullopt;
    }
    std::optional<HttpsUrl> download = parse_https_url(offer.download_url);
    std::optional<HttpsUrl> manifest = parse_https_url(manifest_url);
    if (!download.has_value() || !manifest.has_value()) {
        error = "manifest: url is missing or not a plain https address";
        return std::nullopt;
    }
    if (download->host != manifest->host) {
        error = "manifest: the download must be on the same host as the manifest";
        return std::nullopt;
    }
    if (!is_lower_hex_digest(offer.sha256)) {
        error = "manifest: sha256 must be 64 lower case hex characters";
        return std::nullopt;
    }
    return offer;
}

}  // namespace witty
