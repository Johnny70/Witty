// MODULE: update/version_compare
// RESPONSIBILITY: Implementation of parse_version and is_newer.
// DEPENDS ON: update/version_compare.h
// EXPOSES: see version_compare.h
#include "update/version_compare.h"

#include <cctype>

namespace witty {

namespace {

constexpr size_t kMaxDigits = 4;

// Reads 1-4 digits from `text` between `start` and `end` into `number`.
bool read_number(const std::string& text, size_t start, size_t end, int& number) {
    if (end <= start || end - start > kMaxDigits) {
        return false;
    }
    number = 0;
    for (size_t index = start; index < end; ++index) {
        if (std::isdigit(static_cast<unsigned char>(text[index])) == 0) {
            return false;
        }
        number = number * 10 + (text[index] - '0');
    }
    return true;
}

}  // namespace

std::optional<Version> parse_version(const std::string& text) {
    size_t first_dot = text.find('.');
    size_t second_dot = first_dot == std::string::npos ? std::string::npos : text.find('.', first_dot + 1);
    if (second_dot == std::string::npos) {
        return std::nullopt;
    }
    Version version = {0, 0, 0};
    bool ok = read_number(text, 0, first_dot, version.major) &&
              read_number(text, first_dot + 1, second_dot, version.minor) &&
              read_number(text, second_dot + 1, text.size(), version.patch);
    if (!ok) {
        return std::nullopt;
    }
    return version;
}

bool is_newer(const Version& candidate, const Version& current) {
    if (candidate.major != current.major) {
        return candidate.major > current.major;
    }
    if (candidate.minor != current.minor) {
        return candidate.minor > current.minor;
    }
    return candidate.patch > current.patch;
}

}  // namespace witty
