// MODULE: update/http_client
// RESPONSIBILITY: Implementation of https_get_hop with WinHTTP: one GET, redirects are reported, never followed.
// DEPENDS ON: update/http_hop.h, winhttp, log/log.h
// EXPOSES: see http_hop.h
#include "update/http_hop.h"

#include <windows.h>
#include <winhttp.h>

#include <string>
#include <vector>

#include "log/log.h"

namespace witty {

namespace {

constexpr int kResolveMilliseconds = 8000;
constexpr int kConnectMilliseconds = 8000;
constexpr int kSendMilliseconds = 15000;
constexpr int kReceiveMilliseconds = 15000;
constexpr DWORD kReadChunkBytes = 65536;
constexpr DWORD kMaxLocationCharacters = 4200;  // a little more than the 4096 the redirect policy accepts

// Closes a WinHTTP handle when it goes out of scope.
class HttpHandle {
public:
    explicit HttpHandle(HINTERNET handle) : handle_(handle) {}
    ~HttpHandle() {
        if (handle_ != nullptr) {
            WinHttpCloseHandle(handle_);
        }
    }
    HttpHandle(const HttpHandle&) = delete;
    HttpHandle& operator=(const HttpHandle&) = delete;
    HINTERNET get() const { return handle_; }

private:
    HINTERNET handle_;
};

std::wstring widen(const std::string& ascii) { return std::wstring(ascii.begin(), ascii.end()); }

bool fail(const std::string& step, std::string& error) {
    error = "update download: " + step + " failed, error " + std::to_string(GetLastError());
    log_error("http_client", error);
    return false;
}

bool read_body(HINTERNET request, size_t max_bytes, std::string& body, std::string& error) {
    std::vector<char> chunk(kReadChunkBytes);
    for (;;) {
        DWORD read = 0;
        if (WinHttpReadData(request, chunk.data(), kReadChunkBytes, &read) == 0) {
            return fail("read", error);
        }
        if (read == 0) {
            return true;
        }
        if (body.size() + read > max_bytes) {
            error = "update download: the answer is larger than " + std::to_string(max_bytes) + " bytes";
            log_error("http_client", error);
            return false;
        }
        body.append(chunk.data(), read);
    }
}

}  // namespace

bool https_get_hop(const HttpsUrl& url, size_t max_bytes, std::string& body, HopResult& result, std::string& error) {
    body.clear();
    HttpHandle session(WinHttpOpen(L"Witty", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                                   WINHTTP_NO_PROXY_BYPASS, 0));
    if (session.get() == nullptr) {
        return fail("open", error);
    }
    WinHttpSetTimeouts(session.get(), kResolveMilliseconds, kConnectMilliseconds, kSendMilliseconds,
                       kReceiveMilliseconds);
    HttpHandle connection(WinHttpConnect(session.get(), widen(url.host).c_str(), static_cast<INTERNET_PORT>(url.port), 0));
    if (connection.get() == nullptr) {
        return fail("connect", error);
    }
    HttpHandle request(WinHttpOpenRequest(connection.get(), L"GET", widen(url.path_and_query).c_str(), nullptr,
                                          WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    if (request.get() == nullptr) {
        return fail("request", error);
    }
    DWORD redirect_policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if (WinHttpSetOption(request.get(), WINHTTP_OPTION_REDIRECT_POLICY, &redirect_policy, sizeof(redirect_policy)) == 0) {
        return fail("redirect policy", error);
    }
    if (WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) == 0 ||
        WinHttpReceiveResponse(request.get(), nullptr) == 0) {
        return fail("send", error);
    }
    DWORD status = 0;
    DWORD status_size = sizeof(status);
    if (WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size, WINHTTP_NO_HEADER_INDEX) == 0) {
        return fail("status", error);
    }
    result.status = static_cast<int>(status);
    result.location.clear();
    if (status == 200) {
        return read_body(request.get(), max_bytes, body, error);
    }
    wchar_t location[kMaxLocationCharacters] = {0};
    DWORD location_bytes = sizeof(location) - sizeof(wchar_t);
    if (WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX, location, &location_bytes,
                            WINHTTP_NO_HEADER_INDEX) != 0) {
        for (wchar_t character : std::wstring(location)) {
            result.location.push_back(character < 128 ? static_cast<char>(character) : '');  // non-ASCII is refused later
        }
    }
    return true;
}

}  // namespace witty
