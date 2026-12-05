// MODULE: app/link_opener_windows
// RESPONSIBILITY: open_link for Windows: ShellExecute in the default program.
// DEPENDS ON: app/link_opener.h, log/log.h, text/text_encoding.h, Win32
// EXPOSES: see link_opener.h (open_link)
#include <windows.h>
#include <shellapi.h>

#include "app/link_opener.h"
#include "log/log.h"
#include "text/text_encoding.h"

namespace witty {

bool open_link(const std::string& uri) {
    if (!is_openable_link(uri)) {
        log_error("link_opener", "refused to open link: " + uri.substr(0, 100));
        return false;
    }
    std::wstring target = utf16_from_utf8(uri);
    HINSTANCE result = ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(result) <= 32) {
        log_error("link_opener", "ShellExecute failed for: " + uri.substr(0, 100));
        return false;
    }
    return true;
}

}  // namespace witty
