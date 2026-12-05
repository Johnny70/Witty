// MODULE: session/osc7_path
// RESPONSIBILITY: Implementation of folder_from_osc7_path.
// DEPENDS ON: session/osc7_path.h
// EXPOSES: see osc7_path.h
#include "session/osc7_path.h"

namespace witty {

std::string folder_from_osc7_path(const std::string& path) {
    bool has_slash_before_drive = path.size() >= 3 && path[0] == '/';
    std::string drive_path = has_slash_before_drive ? path.substr(1) : path;
    bool letter = drive_path.size() >= 2 && ((drive_path[0] >= 'a' && drive_path[0] <= 'z') ||
                                              (drive_path[0] >= 'A' && drive_path[0] <= 'Z'));
    bool is_drive_path = letter && drive_path[1] == ':' && (drive_path.size() == 2 || drive_path[2] == '/');
    return is_drive_path ? drive_path : "";
}

}  // namespace witty
