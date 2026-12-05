// MODULE: tests/config/config_loader_test
// RESPONSIBILITY: Test reading witty.conf from a file (temp files only, no real user config).
// DEPENDS ON: config/config_loader.h
// EXPOSES: main
#include <windows.h>

#include <filesystem>
#include <fstream>

#include "check.h"
#include "config/config_loader.h"

namespace {

std::filesystem::path temp_file(const char* name) {
    return std::filesystem::temp_directory_path() / name;
}

int test_missing_file_gives_defaults() {
    witty::Config config = witty::load_config_file(L"C:\\witty_test_missing_directory\\witty.conf");
    CHECK(config.font_size == 18.0f && config.scrollback_lines == 10000);
    return 0;
}

int test_empty_path_gives_defaults() {
    witty::Config config = witty::load_config_file(L"");
    CHECK(config.window_width == 1000);
    return 0;
}

int test_file_is_read() {
    std::filesystem::path path = temp_file("witty_loader_test.conf");
    {
        std::ofstream file(path, std::ios::binary);
        file << "font_size 20\nscrollback_lines 2000\nbogus 1\n";
    }
    witty::Config config = witty::load_config_file(path.wstring());
    std::filesystem::remove(path);
    CHECK(config.font_size == 20.0f && config.scrollback_lines == 2000);
    return 0;
}

int test_oversized_file_is_ignored() {
    std::filesystem::path path = temp_file("witty_loader_big.conf");
    {
        std::ofstream file(path, std::ios::binary);
        file << "font_size 20\n" << std::string(witty::kMaxConfigFileBytes + 1, '#');
    }
    witty::Config config = witty::load_config_file(path.wstring());
    std::filesystem::remove(path);
    CHECK(config.font_size == 18.0f);
    return 0;
}

int test_default_path_is_under_appdata() {
    SetEnvironmentVariableW(L"APPDATA", L"C:\\Users\\test\\AppData\\Roaming");
    CHECK(witty::default_config_path() == L"C:\\Users\\test\\AppData\\Roaming\\Witty\\witty.conf");
    SetEnvironmentVariableW(L"APPDATA", nullptr);
    CHECK(witty::default_config_path().empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_missing_file_gives_defaults() + test_empty_path_gives_defaults() +
                   test_file_is_read() + test_oversized_file_is_ignored() +
                   test_default_path_is_under_appdata();
    return failures == 0 ? 0 : 1;
}
