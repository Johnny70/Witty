// MODULE: app/link_opener
// RESPONSIBILITY: Implementation of the link whitelist (is_openable_link).
// DEPENDS ON: app/link_opener.h
// EXPOSES: see link_opener.h
#include "app/link_opener.h"

#include <array>
#include <cctype>
#include <string_view>

namespace witty {

namespace {

constexpr std::array<std::string_view, 3> kAllowedSchemes = {"http://", "https://", "mailto:"};

bool starts_with_ignoring_case(const std::string& text, std::string_view prefix) {
    if (text.size() < prefix.size()) {
        return false;
    }
    for (size_t index = 0; index < prefix.size(); ++index) {
        unsigned char actual = static_cast<unsigned char>(text[index]);
        if (std::tolower(actual) != prefix[index]) {
            return false;
        }
    }
    return true;
}

}  // namespace

bool is_openable_link(const std::string& uri) {
    bool scheme_allowed = false;
    for (std::string_view scheme : kAllowedSchemes) {
        if (starts_with_ignoring_case(uri, scheme) && uri.size() > scheme.size()) {
            scheme_allowed = true;
        }
    }
    if (!scheme_allowed) {
        return false;
    }
    for (char character : uri) {
        unsigned char byte = static_cast<unsigned char>(character);
        if (byte <= ' ' || byte == 0x7f) {
            return false;
        }
    }
    return true;
}

}  // namespace witty
