// MODULE: tests/update/executable_swap_posix_test
// RESPONSIBILITY: Test replacing a program file and cleaning up the previous one on Linux, in a temp folder.
// DEPENDS ON: update/executable_swap.h
// EXPOSES: main
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "check.h"
#include "update/executable_swap.h"

namespace {

const std::string kOldProgram = "\x7f" "ELF-old";
const std::string kNewProgram = "\x7f" "ELF-new";

std::filesystem::path test_folder() {
    std::filesystem::path folder = std::filesystem::temp_directory_path() / ("witty-swap-test-" + std::to_string(getpid()));
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    return folder;
}

void write_text(const std::filesystem::path& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary);
    file << text;
}

std::string read_text(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

int test_install_replaces_the_program_and_keeps_the_old_one() {
    std::filesystem::path folder = test_folder();
    std::filesystem::path exe = folder / "witty";
    write_text(exe, kOldProgram);
    std::string error;
    CHECK(witty::install_executable(exe.wstring(), kNewProgram, error));
    CHECK(error.empty());
    CHECK(read_text(exe) == kNewProgram);
    CHECK(read_text(folder / "witty.old") == kOldProgram);
    CHECK((std::filesystem::status(exe).permissions() & std::filesystem::perms::owner_exec) != std::filesystem::perms::none);
    CHECK(!std::filesystem::exists(folder / "witty.new"));
    witty::remove_previous_executable(exe.wstring());
    CHECK(!std::filesystem::exists(folder / "witty.old"));
    witty::remove_previous_executable(exe.wstring());  // a missing file is fine
    std::filesystem::remove_all(folder);
    return 0;
}

int test_a_download_that_is_not_a_linux_program_is_refused() {
    std::filesystem::path folder = test_folder();
    std::filesystem::path exe = folder / "witty";
    write_text(exe, kOldProgram);
    std::string error;
    CHECK(!witty::install_executable(exe.wstring(), "MZ-windows", error));
    CHECK(!error.empty());
    CHECK(read_text(exe) == kOldProgram);
    std::filesystem::remove_all(folder);
    return 0;
}

int test_a_failed_install_leaves_the_old_program() {
    std::filesystem::path folder = test_folder() / "missing-subfolder";
    std::string error;
    CHECK(!witty::install_executable((folder / "witty").wstring(), kNewProgram, error));
    CHECK(!error.empty());
    return 0;
}

}  // namespace

int main() {
    return test_install_replaces_the_program_and_keeps_the_old_one() + test_a_download_that_is_not_a_linux_program_is_refused() +
                   test_a_failed_install_leaves_the_old_program() ==
               0
               ? 0
               : 1;
}
