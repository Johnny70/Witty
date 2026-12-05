// MODULE: update/http_client_posix
// RESPONSIBILITY: https_get for Linux with libcurl: https only, time limits, size limit, status 200 only.
// DEPENDS ON: update/http_client.h, libcurl, log/log.h
// EXPOSES: see http_client.h (https_get)
#include <curl/curl.h>

#include <string>

#include "log/log.h"
#include "update/http_client.h"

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

bool https_get(const HttpsUrl& url, size_t max_bytes, std::string& body, std::string& error) {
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
    CURLcode result = curl_easy_perform(handle);
    long status = 0;
    curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);
    curl_easy_cleanup(handle);
    if (state.too_large) {
        body.clear();
        return fail("the answer is larger than " + std::to_string(max_bytes) + " bytes", error);
    }
    if (result != CURLE_OK) {
        body.clear();
        return fail(std::string(curl_error[0] != '\0' ? curl_error : curl_easy_strerror(result)), error);
    }
    if (status != 200) {
        body.clear();
        return fail("the server answered status " + std::to_string(status), error);
    }
    return true;
}

}  // namespace witty
