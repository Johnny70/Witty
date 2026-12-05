// MODULE: update/http_client
// RESPONSIBILITY: One HTTPS download with time limits, a size limit and redirects only to GitHub hosts.
// DEPENDS ON: update/https_url.h (implemented in update/http_follow.cpp on top of update/http_hop.h)
// EXPOSES: https_get
#pragma once

#include <cstddef>
#include <string>

#include "update/https_url.h"

namespace witty {

// Downloads `url` into `body`. Only status 200 counts as success; the body may not exceed `max_bytes`. A redirect is followed
// only as update/redirect_policy.h allows.
// On failure returns false, puts the reason in `error` and logs it.
bool https_get(const HttpsUrl& url, size_t max_bytes, std::string& body, std::string& error);

}  // namespace witty
