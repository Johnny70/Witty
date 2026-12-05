// MODULE: update/redirect_policy
// RESPONSIBILITY: Implementation of is_redirect_status and parse_redirect_url.
// DEPENDS ON: update/redirect_policy.h
// EXPOSES: see redirect_policy.h
#include "update/redirect_policy.h"

namespace witty {

namespace {

constexpr size_t kMaxRedirectLength = 4096;
const std::string kScheme = "https://";
const char* const kAllowedHosts[] = {"github.com", "objects.githubusercontent.com", "release-assets.githubusercontent.com"};

bool host_is_allowed(const std::string& host) {
    for (const char* allowed : kAllowedHosts) {
        if (host == allowed) {
            return true;
        }
    }
    return false;
}

// Visible ASCII only (33 to 126); that excludes spaces and control characters. '#', '\\' and '"' are refused too.
bool all_characters_allowed(const std::string& text) {
    for (char character : text) {
        unsigned char code = static_cast<unsigned char>(character);
        if (code < 33 || code > 126 || character == '#' || character == '\\' || character == '"') {
            return false;
        }
    }
    return true;
}

}  // namespace

bool is_redirect_status(int status) {
    return status == 301 || status == 302 || status == 303 || status == 307 || status == 308;
}

std::optional<HttpsUrl> parse_redirect_url(const std::string& location) {
    if (location.size() > kMaxRedirectLength || location.rfind(kScheme, 0) != 0 || !all_characters_allowed(location)) {
        return std::nullopt;
    }
    std::string rest = location.substr(kScheme.size());
    size_t path_start = rest.find_first_of("/?");
    std::string host = rest.substr(0, path_start);
    std::string path = path_start == std::string::npos ? "/" : rest.substr(path_start);
    if (path[0] == '?') {
        path = "/" + path;
    }
    if (!host_is_allowed(host)) {
        return std::nullopt;
    }
    HttpsUrl url;
    url.host = host;
    url.port = 443;
    url.path_and_query = path;
    return url;
}

}  // namespace witty
