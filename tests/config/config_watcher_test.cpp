// MODULE: tests/config/config_watcher_test
// RESPONSIBILITY: Test that a saved, created or deleted file is noticed exactly once.
// DEPENDS ON: config/config_watcher.h
// EXPOSES: main
#include <filesystem>
#include <fstream>
#include <string>

#include "check.h"
#include "config/config_watcher.h"

namespace {

std::filesystem::path test_path() { return std::filesystem::temp_directory_path() / "witty-config-watcher-test.conf"; }

void write_file(const std::filesystem::path& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << text;
}

int test_create_save_and_delete_are_each_noticed_once() {
    std::filesystem::path path = test_path();
    std::filesystem::remove(path);
    witty::ConfigWatcher watcher(path);
    CHECK(!watcher.changed());
    write_file(path, "padding 4\n");
    CHECK(watcher.changed());
    CHECK(!watcher.changed());
    write_file(path, "padding 4\nfont_size 20\n");  // another size, so the stamp differs at any clock resolution
    CHECK(watcher.changed());
    CHECK(!watcher.changed());
    std::filesystem::remove(path);
    CHECK(watcher.changed());
    CHECK(!watcher.changed());
    return 0;
}

int test_existing_file_counts_as_seen_and_empty_path_never_changes() {
    std::filesystem::path path = test_path();
    write_file(path, "padding 4\n");
    witty::ConfigWatcher watcher(path);
    CHECK(!watcher.changed());
    std::filesystem::remove(path);
    witty::ConfigWatcher nothing{std::filesystem::path()};
    CHECK(!nothing.changed());
    return 0;
}

}  // namespace

int main() {
    int failures = test_create_save_and_delete_are_each_noticed_once() +
                   test_existing_file_counts_as_seen_and_empty_path_never_changes();
    return failures == 0 ? 0 : 1;
}
