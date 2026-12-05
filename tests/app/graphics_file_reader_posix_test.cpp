// MODULE: tests/app/graphics_file_reader_posix_test
// RESPONSIBILITY: Test the Linux graphics file whitelist and the start folder check.
// DEPENDS ON: app/graphics_file_reader.h, app/start_directory.h
// EXPOSES: main
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "app/graphics_file_reader.h"
#include "app/start_directory.h"
#include "check.h"

namespace {

std::filesystem::path make_file(const std::string& name, const std::string& content) {
    std::filesystem::path path = std::filesystem::temp_directory_path() / (std::to_string(getpid()) + name);
    std::ofstream(path, std::ios::binary) << content;
    return path;
}

int test_temp_file_is_read_and_t_equals_t_file_is_deleted() {
    std::filesystem::path plain = make_file("-image.png", "abc");
    std::string bytes;
    std::string error;
    CHECK(witty::read_graphics_file(plain.string(), false, bytes, error) && bytes == "abc");
    CHECK(std::filesystem::exists(plain));
    CHECK(!witty::read_graphics_file(plain.string(), true, bytes, error));  // name lacks tty-graphics-protocol
    std::filesystem::remove(plain);
    std::filesystem::path protocol = make_file("-tty-graphics-protocol-1", "xyz");
    CHECK(witty::read_graphics_file(protocol.string(), true, bytes, error) && bytes == "xyz");
    CHECK(!std::filesystem::exists(protocol));
    return 0;
}

int test_relative_parent_empty_and_missing_paths_are_refused() {
    std::string bytes;
    std::string error;
    CHECK(!witty::read_graphics_file("relative.png", false, bytes, error));
    CHECK(!witty::read_graphics_file("/tmp/../etc/passwd", false, bytes, error));
    CHECK(!witty::read_graphics_file("/etc/passwd", false, bytes, error));
    CHECK(!witty::read_graphics_file("/tmp/witty-missing-file.png", false, bytes, error));
    CHECK(error.rfind("EPERM:", 0) == 0);
    return 0;
}

int test_empty_file_is_refused() {
    std::filesystem::path empty = make_file("-empty.png", "");
    std::string bytes;
    std::string error;
    CHECK(!witty::read_graphics_file(empty.string(), false, bytes, error));
    std::filesystem::remove(empty);
    return 0;
}

int test_start_directory_accepts_existing_absolute_folders_only() {
    CHECK(witty::checked_start_directory("").empty());
    CHECK(witty::checked_start_directory("/tmp") == L"/tmp");
    CHECK(witty::checked_start_directory("relative").empty());
    CHECK(witty::checked_start_directory("/tmp/..").empty());
    CHECK(witty::checked_start_directory("/witty-no-such-folder").empty());
    CHECK(witty::checked_start_directory("/tmp\n").empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_temp_file_is_read_and_t_equals_t_file_is_deleted() +
                   test_relative_parent_empty_and_missing_paths_are_refused() + test_empty_file_is_refused() +
                   test_start_directory_accepts_existing_absolute_folders_only();
    return failures == 0 ? 0 : 1;
}
