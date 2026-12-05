// MODULE: update/update_steps
// RESPONSIBILITY: The two network steps of an update, with the download function passed in so they can be tested.
// DEPENDS ON: update/update_manifest.h, update/https_url.h, update/version_compare.h, update/sha256.h, update/zip_reader.h
// EXPOSES: FetchFunction, find_newer_version, download_verified_update
#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>

#include "update/https_url.h"
#include "update/update_manifest.h"

namespace witty {

// Same shape as https_get.
using FetchFunction = std::function<bool(const HttpsUrl&, size_t, std::string&, std::string&)>;

// Fetches the manifest at `manifest_url` and returns its offer when it is newer than `current_version`.
// Returns nullopt when up to date (error stays empty) or when something failed (error says what).
std::optional<UpdateOffer> find_newer_version(const std::string& manifest_url, const std::string& current_version,
                                              const FetchFunction& fetch, std::string& error);

// Downloads the zip file named by `offer`, checks its SHA-256 and puts the unpacked witty.exe in `bytes`.
// False with `error` on any problem (bytes is then empty).
bool download_verified_update(const UpdateOffer& offer, const FetchFunction& fetch, std::string& bytes,
                              std::string& error);

}  // namespace witty
