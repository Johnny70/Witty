// MODULE: update/version_compare
// RESPONSIBILITY: Read "major.minor.patch" version texts and tell which one is newer.
// DEPENDS ON: standard library
// EXPOSES: Version, parse_version, is_newer
#pragma once

#include <optional>
#include <string>

namespace witty {

struct Version {
    int major;
    int minor;
    int patch;
};

// Accepts exactly three numbers of 1-4 digits separated by dots, for example "1.2.10". Else nullopt.
std::optional<Version> parse_version(const std::string& text);

// True when `candidate` is higher than `current`.
bool is_newer(const Version& candidate, const Version& current);

}  // namespace witty
