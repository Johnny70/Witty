// MODULE: find/url_finder
// RESPONSIBILITY: Find a plain-text http(s) URL at a screen position (not marked with OSC 8).
// DEPENDS ON: find/line_chars.h
// EXPOSES: UrlAtPoint, url_at
#pragma once

#include <optional>
#include <string>

#include "vt/screen.h"
#include "vt/selection.h"

namespace witty {

struct UrlAtPoint {
    std::string url;
    LinePoint first;
    LinePoint last;
};

// A URL starts with http:// or https:// and ends before a space or a character URLs do not
// contain (< > " ' ` | { } \ ^). Sentence punctuation after it (. , ; : ! ?) and an unbalanced
// closing ) or ] are not part of it. URLs that autowrap onto the next rows are joined.
// Returns nothing when `point` is not on a URL.
std::optional<UrlAtPoint> url_at(const Screen& screen, LinePoint point);

}  // namespace witty
