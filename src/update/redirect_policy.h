// MODULE: update/redirect_policy
// RESPONSIBILITY: Decide where an update download may be redirected to: only https addresses on GitHub's own hosts.
// DEPENDS ON: update/https_url.h
// EXPOSES: kMaxRedirects, is_redirect_status, parse_redirect_url
#pragma once

#include <optional>
#include <string>

#include "update/https_url.h"

namespace witty {

// A download follows at most this many redirects (GitHub needs two: latest -> versioned address -> release-assets).
inline constexpr int kMaxRedirects = 5;

// True for 301, 302, 303, 307 and 308.
bool is_redirect_status(int status);

// Reads the Location header of a redirect. Accepts only an absolute "https://<host>/..." address where <host> is one of
// github.com, objects.githubusercontent.com or release-assets.githubusercontent.com, without user name, port, fragment,
// spaces or control characters, at most 4096 characters long (GitHub's signed addresses are about 1000). nullopt for
// anything else, including relative addresses.
std::optional<HttpsUrl> parse_redirect_url(const std::string& location);

}  // namespace witty
