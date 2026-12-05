// MODULE: update/zip_reader
// RESPONSIBILITY: Take exactly one named file out of a zip archive held in memory, with strict checks.
// DEPENDS ON: vt/graphics/inflate_raw.h
// EXPOSES: extract_zip_entry
#pragma once

#include <cstddef>
#include <string>

namespace witty {

// Finds the entry called exactly `entry_name` (no folders; it must exist once) in `zip` and puts its
// uncompressed bytes in `output`. Only stored and deflated entries without encryption are accepted, the
// uncompressed size may not exceed `max_size` and the CRC-32 must match. Everything in the archive is hostile:
// all offsets and sizes are bounds checked. Returns false with `error` set (output is cleared) on any problem.
bool extract_zip_entry(const std::string& zip, const std::string& entry_name, size_t max_size, std::string& output,
                       std::string& error);

}  // namespace witty
