// MODULE: tests/app/last_folder_store_test
// RESPONSIBILITY: Test saving and loading the last folder in the temp folder.
// DEPENDS ON: app/last_folder_store.h
// EXPOSES: main
#include <filesystem>
#include <fstream>
#include <string>

#include "app/last_folder_store.h"
#include "check.h"

namespace {

std::filesystem::path test_folder() { return std::filesystem::temp_directory_path() / "witty-last-folder-test"; }

int test_save_then_load_returns_the_folder_and_the_newest_wins() {
    std::filesystem::remove_all(test_folder());
    std::filesystem::path path = test_folder() / "last_folder.txt";
    std::string error;
    CHECK(witty::save_last_folder(path, "C:/Users/me/my project", error));
    CHECK(witty::load_last_folder(path) == "C:/Users/me/my project");
    CHECK(witty::save_last_folder(path, "D:/work", error));
    CHECK(witty::load_last_folder(path) == "D:/work");
    std::filesystem::remove_all(test_folder());
    return 0;
}

int test_missing_and_broken_files_give_no_folder() {
    std::filesystem::remove_all(test_folder());
    CHECK(witty::load_last_folder(std::filesystem::path()).empty());
    CHECK(witty::load_last_folder(test_folder() / "nothing-here.txt").empty());
    std::filesystem::path path = test_folder() / "broken.txt";
    std::filesystem::create_directories(test_folder());
    {
        std::ofstream file(path, std::ios::binary);
        file << "garbage\n";
    }
    CHECK(witty::load_last_folder(path).empty());
    std::filesystem::remove_all(test_folder());
    return 0;
}

int test_default_path_names_last_folder_txt() {
    std::filesystem::path path = witty::default_last_folder_path();
    CHECK(path.empty() || path.filename() == "last_folder.txt");
    return 0;
}

}  // namespace

int main() {
    int failures = test_save_then_load_returns_the_folder_and_the_newest_wins() +
                   test_missing_and_broken_files_give_no_folder() + test_default_path_names_last_folder_txt();
    return failures == 0 ? 0 : 1;
}
