// MODULE: update/http_client_posix
// RESPONSIBILITY: https_get_hop for Linux with libcurl: https only, time limits, size limit, redirects reported, never followed.
// DEPENDS ON: update/http_hop.h, libcurl, log/log.h
// EXPOSES: see http_hop.h (https_get_hop)
#include <curl/curl.h>

#include <string>

#include "log/log.h"
#include "update/http_hop.h"

namespace witty {

namespace {

constexpr long kConnectTimeoutSeconds = 15;
constexpr long kTotalTimeoutSeconds = 120;

struct DownloadState {
    std::string* body;
    size_t max_bytes;
    bool too_large;
};

size_t collect_bytes(char* data, size_t item_size, size_t item_count, void* user_data) {
    DownloadState* state = static_cast<DownloadState*>(user_data);
    size_t count = item_size * item_count;
    if (state->body->size() + count > state->max_bytes) {
        state->too_large = true;
        return 0;  // makes curl abort the transfer
    }
    state->body->append(data, count);
    return count;
}

bool fail(const std::string& reason, std::string& error) {
    error = "https download: " + reason;
    log_error("http_client", error);
    return false;
}

std::string build_address(const HttpsUrl& url) {
    return "https://" + url.host + ":" + std::to_string(url.port) + url.path_and_query;
}

}  // namespace

bool https_get_hop(const HttpsUrl& url, size_t max_bytes, std::string& body, HopResult& result, std::string& error) {
    body.clear();
    CURL* handle = curl_easy_init();
    if (handle == nullptr) {
        return fail("libcurl could not start", error);
    }
    std::string address = build_address(url);
    DownloadState state{&body, max_bytes, false};
    char curl_error[CURL_ERROR_SIZE] = {0};
    curl_easy_setopt(handle, CURLOPT_URL, address.c_str());
    curl_easy_setopt(handle, CURLOPT_PROTOCOLS_STR, "https");
    curl_easy_setopt(handle, CURLOPT_REDIR_PROTOCOLS_STR, "https");
    curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT, kConnectTimeoutSeconds);
    curl_easy_setopt(handle, CURLOPT_TIMEOUT, kTotalTimeoutSeconds);
    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, collect_bytes);
    curl_easy_setopt(handle, CURLOPT_WRITEDATA, &state);
    curl_easy_setopt(handle, CURLOPT_ERRORBUFFER, curl_error);
    curl_easy_setopt(handle, CURLOPT_USERAGENT, "Witty");
    CURLcode curl_result = curl_easy_perform(handle);
    long status = 0;
    curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);
    char* redirect_address = nullptr;
    curl_easy_getinfo(handle, CURLINFO_REDIRECT_URL, &redirect_address);
    result.status = static_cast<int>(status);
    result.location = redirect_address != nullptr ? redirect_address : "";
    curl_easy_cleanup(handle);
    if (state.too_large) {
        body.clear();
        return fail("the answer is larger than " + std::to_string(max_bytes) + " bytes", error);
    }
    if (curl_result != CURLE_OK) {
        body.clear();
        return fail(std::string(curl_error[0] != '\0' ? curl_error : curl_easy_strerror(curl_result)), error);
    }
    return true;
}

}  // namespace witty
