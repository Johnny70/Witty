// MODULE: update/https_url
// RESPONSIBILITY: Accept only plain https addresses and split them into host, port and path.
// DEPENDS ON: standard library
// EXPOSES: HttpsUrl, parse_https_url
#pragma once

#include <optional>
#include <string>

namespace witty {

struct HttpsUrl {
    std::string host;           // lower case
    int port;                   // 443 unless the address names another
    std::string path_and_query;  // starts with "/"
};

// Accepts "https://host[:port][/path][?query]" of at most 200 characters made of letters, digits and
// - . _ ~ : / ? = & % . No user name, no spaces, no other scheme. nullopt for anything else.
std::optional<HttpsUrl> parse_https_url(const std::string& text);

}  // namespace witty
