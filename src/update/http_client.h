// MODULE: update/http_client
// RESPONSIBILITY: One HTTPS GET with WinHTTP, with time limits and a size limit.
// DEPENDS ON: update/https_url.h, winhttp, log/log.h
// EXPOSES: https_get
#pragma once

#include <cstddef>
#include <string>

#include "update/https_url.h"

namespace witty {

// Downloads `url` into `body`. Only status 200 counts as success; the body may not exceed `max_bytes`.
// On failure returns false, puts the reason in `error` and logs it.
bool https_get(const HttpsUrl& url, size_t max_bytes, std::string& body, std::string& error);

}  // namespace witty
