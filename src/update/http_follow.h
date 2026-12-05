// MODULE: update/http_follow
// RESPONSIBILITY: Follow redirects hop by hop under the redirect policy, on top of a one-request function.
// DEPENDS ON: update/http_hop.h, update/redirect_policy.h
// EXPOSES: HopFunction, get_following_redirects
#pragma once

#include <functional>

#include "update/http_hop.h"

namespace witty {

// Same shape as https_get_hop; tests pass a fake so no network is needed.
using HopFunction = std::function<bool(const HttpsUrl&, size_t, std::string&, HopResult&, std::string&)>;

// Fetches `url`. A redirect is followed only when parse_redirect_url accepts its Location, at most kMaxRedirects times.
// Only status 200 counts as success. On failure returns false and puts the reason in `error` (the hop function logs its own).
bool get_following_redirects(const HttpsUrl& url, size_t max_bytes, const HopFunction& hop, std::string& body,
                             std::string& error);

}  // namespace witty
