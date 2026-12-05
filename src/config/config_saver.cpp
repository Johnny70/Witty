// MODULE: config/config_saver
// RESPONSIBILITY: Implementation of read_config_text and save_config_text.
// DEPENDS ON: config/config_saver.h
// EXPOSES: see config_saver.h
#include "config/config_saver.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>

#include "config/config_loader.h"
#include "log/log.h"

namespace witty {

std::string read_config_text(const std::filesystem::path& path, bool& ok) {
    ok = true;
    std::error_code error;
    if (path.empty() || !std::filesystem::exists(path, error)) {
        return "";
    }
    std::uintmax_t size = std::filesystem::file_size(path, error);
    if (error || size > kMaxConfigFileBytes) {
        log_error("config_saver", "witty.conf unreadable or larger than 64 KiB");
        ok = false;
        return "";
    }
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        log_error("config_saver", "witty.conf could not be opened for reading");
        ok = false;
        return "";
    }
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

bool save_config_text(const std::filesystem::path& path, const std::string& text) {
    if (path.empty()) {
        log_error("config_saver", "no config path, no application data folder");
        return false;
    }
    if (text.size() > kMaxConfigFileBytes) {
        log_error("config_saver", "refused to write a witty.conf larger than 64 KiB");
        return false;
    }
    const std::filesystem::path& target = path;
    std::error_code error;
    std::filesystem::create_directories(target.parent_path(), error);
    if (error) {
        log_error("config_saver", "config folder could not be created: " + error.message());
        return false;
    }
    std::filesystem::path temporary = target;
    temporary += L".tmp";
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        file.write(text.data(), static_cast<std::streamsize>(text.size()));
        file.flush();
        if (!file) {
            log_error("config_saver", "temporary config file could not be written");
            return false;
        }
    }
    std::filesystem::rename(temporary, target, error);
    if (error) {
        log_error("config_saver", "replacing witty.conf failed: " + error.message());
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        return false;
    }
    return true;
}

}  // namespace witty
