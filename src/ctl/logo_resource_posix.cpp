// MODULE: ctl/logo_resource_posix
// RESPONSIBILITY: load_logo_png for Linux: the icon file the installer put in the icon folders; no icon, no logo (the text is still shown).
// DEPENDS ON: ctl/logo_resource.h, paths/user_folders.h
// EXPOSES: see logo_resource.h
#include "ctl/logo_resource.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

#include "paths/user_folders.h"

namespace witty {

namespace {

constexpr std::size_t kMaxLogoBytes = 4 * 1024 * 1024;
const char kIconPath[] = "icons/hicolor/256x256/apps/witty.png";

std::vector<std::filesystem::path> candidates() {
    std::vector<std::filesystem::path> paths;
    const char* data_home = std::getenv("XDG_DATA_HOME");
    if (data_home != nullptr && data_home[0] == '/') {
        paths.push_back(std::filesystem::path(data_home) / kIconPath);
    }
    if (!home_directory().empty()) {
        paths.push_back(home_directory() / ".local/share" / kIconPath);
    }
    paths.push_back(std::filesystem::path("/usr/local/share") / kIconPath);
    paths.push_back(std::filesystem::path("/usr/share") / kIconPath);
    return paths;
}

}  // namespace

bool load_logo_png(std::string& bytes) {
    for (const std::filesystem::path& path : candidates()) {
        std::error_code error;
        std::uintmax_t size = std::filesystem::file_size(path, error);
        if (error || size == 0 || size > kMaxLogoBytes) {
            continue;
        }
        std::ifstream file(path, std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        if (!bytes.empty()) {
            return true;
        }
    }
    return false;
}

}  // namespace witty
