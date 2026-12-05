// MODULE: config/config_saver
// RESPONSIBILITY: Read and write the text of witty.conf as a whole, so a half-written file is never seen.
// DEPENDS ON: config/config_loader.h (kMaxConfigFileBytes), log/log.h, paths/app_data_folder.h
// EXPOSES: read_config_text, save_config_text
#pragma once

#include <filesystem>
#include <string>

namespace witty {

// The file text. Missing file: "" and `ok` true. Unreadable or larger than kMaxConfigFileBytes: ""
// and `ok` false (logged).
std::string read_config_text(const std::filesystem::path& path, bool& ok);

// Writes `text` to a temporary file next to `path` and then replaces `path` with it, creating the
// folder when needed. Refuses text larger than kMaxConfigFileBytes. Returns false and logs on any
// failure; the old file is then unchanged.
bool save_config_text(const std::filesystem::path& path, const std::string& text);

}  // namespace witty
