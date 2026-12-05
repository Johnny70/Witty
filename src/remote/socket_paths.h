// MODULE: remote/socket_paths
// RESPONSIBILITY: Name the Unix socket of a Witty process and the folder that holds all of them.
// DEPENDS ON: standard library, POSIX getuid
// EXPOSES: remote_socket_folder, remote_socket_path, process_id_of_socket_file
#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace witty {

// $XDG_RUNTIME_DIR/witty when that variable is an absolute path, else /tmp/witty-<uid>.
std::filesystem::path remote_socket_folder();

// <folder>/witty-<process id>.sock
std::filesystem::path remote_socket_path(unsigned long process_id);

// "witty-1234.sock" -> 1234; anything else (other names, no digits, trailing text) -> nullopt.
std::optional<unsigned long> process_id_of_socket_file(const std::string& file_name);

}  // namespace witty
