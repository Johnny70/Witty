// MODULE: app/link_opener
// RESPONSIBILITY: Decide which hyperlink targets may be opened and open them with the system.
// DEPENDS ON: log/log.h
// EXPOSES: is_openable_link, open_link
#pragma once

#include <string>

namespace witty {

// True only for http://, https:// and mailto: targets (scheme compared case-insensitively)
// that contain no spaces or control characters. Everything else is refused.
bool is_openable_link(const std::string& uri);

// Opens the target in the default program. Returns false (and logs) when it is refused or fails.
bool open_link(const std::string& uri);

}  // namespace witty
