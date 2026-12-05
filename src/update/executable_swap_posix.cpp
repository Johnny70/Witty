// MODULE: update/executable_swap_posix
// RESPONSIBILITY: Implementation of install_executable and remove_previous_executable for Linux: write "<exe>.new", rename the running program to "<exe>.old", rename the new one into place.
// DEPENDS ON: update/executable_swap.h, log/log.h
// EXPOSES: see executable_swap.h
#include "update/executable_swap.h"

#include <sys/stat.h>

#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "log/log.h"

namespace witty {

namespace {

constexpr mode_t kProgramMode = S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;  // 0755

bool fail(const std::string& step, const std::string& reason, std::string& error) {
    error = "update install: " + step + " failed: " + reason;
    log_error("executable_swap", error);
    return false;
}

bool write_whole_file(const std::filesystem::path& path, const std::string& bytes) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    file.close();
    return file.good();
}

}  // namespace

bool install_executable(const std::wstring& exe_path, const std::string& bytes, std::string& error) {
    if (bytes.size() < 4 || bytes.compare(0, 4, "\x7f" "ELF") != 0) {
        error = "update install: the download is not a Linux program";
        log_error("executable_swap", error);
        return false;
    }
    std::filesystem::path program(exe_path);
    std::filesystem::path new_path = program;
    new_path += ".new";
    std::filesystem::path old_path = program;
    old_path += ".old";
    if (!write_whole_file(new_path, bytes)) {
        std::string reason = std::strerror(errno);
        std::error_code ignored;
        std::filesystem::remove(new_path, ignored);
        return fail("writing the new file", reason, error);
    }
    std::error_code result;
    std::filesystem::permissions(new_path, static_cast<std::filesystem::perms>(kProgramMode), result);
    if (result) {
        std::filesystem::remove(new_path, result);
        return fail("making the new file executable", std::strerror(errno), error);
    }
    std::filesystem::rename(program, old_path, result);  // the running program keeps working: it is the same inode
    if (result) {
        std::string reason = result.message();
        std::filesystem::remove(new_path, result);
        return fail("moving the current program aside", reason, error);
    }
    std::filesystem::rename(new_path, program, result);
    if (result) {
        std::string reason = result.message();
        std::error_code restore;
        std::filesystem::rename(old_path, program, restore);
        if (restore) {
            log_error("executable_swap", "the old program could not be put back: " + restore.message());
        }
        std::filesystem::remove(new_path, restore);
        return fail("moving the new program into place", reason, error);
    }
    return true;
}

void remove_previous_executable(const std::wstring& exe_path) {
    std::filesystem::path old_path{std::filesystem::path(exe_path)};
    old_path += ".old";
    std::error_code result;
    std::filesystem::remove(old_path, result);  // a missing file is fine
    if (result) {
        log_error("executable_swap", "cannot delete the previous program: " + result.message());
    }
}

}  // namespace witty
