// MODULE: tests/config/config_saver_test
// RESPONSIBILITY: Test reading and writing witty.conf text (temporary folder only, no real user config).
// DEPENDS ON: config/config_saver.h, config/config_loader.h
// EXPOSES: main
#include <filesystem>
#include <fstream>

#include "check.h"
#include "config/config_loader.h"
#include "config/config_saver.h"

namespace {

std::filesystem::path temp_folder() { return std::filesystem::temp_directory_path() / "witty_saver_test"; }

int test_missing_file_reads_as_empty_and_ok() {
    bool ok = false;
    CHECK(witty::read_config_text(L"C:\\witty_test_missing_directory\\witty.conf", ok).empty());
    CHECK(ok);
    return 0;
}

int test_save_creates_folder_replaces_file_and_leaves_no_temporary() {
    std::filesystem::remove_all(temp_folder());
    std::filesystem::path path = temp_folder() / "inner" / "witty.conf";
    CHECK(witty::save_config_text(path.wstring(), "font_size 20\n"));
    CHECK(witty::save_config_text(path.wstring(), "font_size 22\r\npadding 3\r\n"));
    bool ok = false;
    std::string text = witty::read_config_text(path.wstring(), ok);
    CHECK(ok && text == "font_size 22\r\npadding 3\r\n");
    CHECK(!std::filesystem::exists(path.wstring() + L".tmp"));
    std::filesystem::remove_all(temp_folder());
    return 0;
}

int test_oversized_text_and_empty_path_are_refused_and_old_file_stays() {
    std::filesystem::remove_all(temp_folder());
    std::filesystem::path path = temp_folder() / "witty.conf";
    CHECK(witty::save_config_text(path.wstring(), "padding 1\n"));
    CHECK(!witty::save_config_text(path.wstring(), std::string(witty::kMaxConfigFileBytes + 1, 'x')));
    CHECK(!witty::save_config_text(L"", "padding 2\n"));
    bool ok = false;
    CHECK(witty::read_config_text(path.wstring(), ok) == "padding 1\n" && ok);
    std::filesystem::remove_all(temp_folder());
    return 0;
}

int test_oversized_file_is_not_read() {
    std::filesystem::remove_all(temp_folder());
    std::filesystem::create_directories(temp_folder());
    std::filesystem::path path = temp_folder() / "big.conf";
    {
        std::ofstream file(path, std::ios::binary);
        file << std::string(witty::kMaxConfigFileBytes + 1, 'x');
    }
    bool ok = true;
    CHECK(witty::read_config_text(path.wstring(), ok).empty());
    CHECK(!ok);
    std::filesystem::remove_all(temp_folder());
    return 0;
}

}  // namespace

int main() {
    int failures = test_missing_file_reads_as_empty_and_ok() +
                   test_save_creates_folder_replaces_file_and_leaves_no_temporary() +
                   test_oversized_text_and_empty_path_are_refused_and_old_file_stays() +
                   test_oversized_file_is_not_read();
    return failures == 0 ? 0 : 1;
}
