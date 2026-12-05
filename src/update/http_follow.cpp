// MODULE: update/http_follow
// RESPONSIBILITY: Implementation of get_following_redirects and https_get.
// DEPENDS ON: update/http_follow.h, update/http_client.h, update/redirect_policy.h, log/log.h
// EXPOSES: see http_follow.h and http_client.h
#include "update/http_follow.h"

#include "log/log.h"
#include "update/http_client.h"
#include "update/redirect_policy.h"

namespace witty {

bool get_following_redirects(const HttpsUrl& url, size_t max_bytes, const HopFunction& hop, std::string& body,
                             std::string& error) {
    body.clear();
    HttpsUrl current = url;
    for (int redirects = 0; redirects <= kMaxRedirects; ++redirects) {
        HopResult result;
        if (!hop(current, max_bytes, body, result, error)) {
            body.clear();
            return false;
        }
        if (result.status == 200) {
            return true;
        }
        body.clear();
        if (!is_redirect_status(result.status)) {
            error = "update download: the server answered " + std::to_string(result.status);
            log_error("http_follow", error);
            return false;
        }
        std::optional<HttpsUrl> next = parse_redirect_url(result.location);
        if (!next.has_value()) {
            error = "update download: refused a redirect to an address that is not on GitHub";
            log_error("http_follow", error + " (status " + std::to_string(result.status) + ", host " + current.host + ")");
            return false;
        }
        current = *next;
    }
    error = "update download: more than " + std::to_string(kMaxRedirects) + " redirects";
    log_error("http_follow", error);
    return false;
}

bool https_get(const HttpsUrl& url, size_t max_bytes, std::string& body, std::string& error) {
    return get_following_redirects(url, max_bytes, https_get_hop, body, error);
}

}  // namespace witty
