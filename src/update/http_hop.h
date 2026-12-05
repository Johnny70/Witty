// MODULE: update/http_hop
// RESPONSIBILITY: Declare the one-request download step that each platform implements (WinHTTP or libcurl) and its result.
// DEPENDS ON: update/https_url.h
// EXPOSES: HopResult, https_get_hop
#pragma once

#include <cstddef>
#include <string>

#include "update/https_url.h"

namespace witty {

struct HopResult {
    int status = 0;        // HTTP status code of the answer
    std::string location;  // Location header, only set for a redirect status
};

// Sends one GET to `url` and never follows a redirect. Returns true when the server answered at all (any status); then
// `result` is set and `body` holds the answer, which may not exceed `max_bytes`. Returns false, with the reason in `error`
// and in the log, when no answer arrived or the answer was too large.
bool https_get_hop(const HttpsUrl& url, size_t max_bytes, std::string& body, HopResult& result, std::string& error);

}  // namespace witty
