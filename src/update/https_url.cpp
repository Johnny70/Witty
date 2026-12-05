// MODULE: update/https_url
// RESPONSIBILITY: Implementation of parse_https_url.
// DEPENDS ON: update/https_url.h
// EXPOSES: see https_url.h
#include "update/https_url.h"

#include <cctype>

namespace witty {

namespace {

constexpr size_t kMaxUrlLength = 200;
constexpr int kMaxPort = 65535;
const std::string kScheme = "https://";

bool all_characters_allowed(const std::string& text) {
    for (char character : text) {
        bool allowed = std::isalnum(static_cast<unsigned char>(character)) != 0 ||
                       std::string("-._~:/?=&%").find(character) != std::string::npos;
        if (!allowed) {
            return false;
        }
    }
    return true;
}

// Reads the digits of a port. Returns -1 when it is empty, not numeric or too large.
int parse_port(const std::string& digits) {
    if (digits.empty() || digits.size() > 5) {
        return -1;
    }
    int port = 0;
    for (char character : digits) {
        if (std::isdigit(static_cast<unsigned char>(character)) == 0) {
            return -1;
        }
        port = port * 10 + (character - '0');
    }
    return port >= 1 && port <= kMaxPort ? port : -1;
}

}  // namespace

std::optional<HttpsUrl> parse_https_url(const std::string& text) {
    if (text.size() > kMaxUrlLength || text.rfind(kScheme, 0) != 0 || !all_characters_allowed(text)) {
        return std::nullopt;
    }
    std::string rest = text.substr(kScheme.size());
    size_t path_start = rest.find_first_of("/?");
    std::string authority = rest.substr(0, path_start);
    std::string path = path_start == std::string::npos ? "/" : rest.substr(path_start);
    if (path[0] == '?') {
        path = "/" + path;
    }
    HttpsUrl url;
    url.port = 443;
    size_t colon = authority.find(':');
    if (colon != std::string::npos) {
        url.port = parse_port(authority.substr(colon + 1));
        authority = authority.substr(0, colon);
        if (url.port < 0) {
            return std::nullopt;
        }
    }
    if (authority.empty() || authority.find('%') != std::string::npos) {
        return std::nullopt;
    }
    for (char character : authority) {
        url.host.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(character))));
    }
    url.path_and_query = path;
    return url;
}

}  // namespace witty
