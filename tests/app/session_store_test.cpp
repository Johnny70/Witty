// MODULE: tests/app/session_store_test
// RESPONSIBILITY: Test saving and loading the session file in the temp folder.
// DEPENDS ON: app/session_store.h
// EXPOSES: main
#include <filesystem>
#include <fstream>
#include <string>

#include "app/session_store.h"
#include "check.h"

namespace {

std::filesystem::path test_folder() { return std::filesystem::temp_directory_path() / "witty-session-store-test"; }

witty::SavedSession one_tab() {
    witty::SavedTab tab;
    tab.title = "t";
    tab.panes = {{"C:/Windows"}};
    tab.shape.pane_id = 0;
    witty::SavedSession session;
    session.tabs = {tab};
    return session;
}

int test_save_then_load_returns_the_same_session() {
    std::filesystem::remove_all(test_folder());
    std::filesystem::path path = test_folder() / "session.txt";
    std::filesystem::path temporary = path;
    temporary += ".tmp";
    std::string error;
    CHECK(witty::save_session_file(path, one_tab(), error));
    CHECK(!std::filesystem::exists(temporary));
    witty::SavedSession loaded;
    CHECK(witty::load_session_file(path, loaded, error));
    CHECK(loaded.tabs.size() == 1 && loaded.tabs[0].title == "t" && loaded.tabs[0].panes[0].folder == "C:/Windows");
    witty::SavedSession again = one_tab();
    again.tabs[0].title = "second";
    CHECK(witty::save_session_file(path, again, error));
    CHECK(witty::load_session_file(path, loaded, error) && loaded.tabs[0].title == "second");
    std::filesystem::remove_all(test_folder());
    return 0;
}

int test_missing_empty_and_broken_files_are_refused() {
    std::filesystem::remove_all(test_folder());
    witty::SavedSession loaded;
    std::string error;
    CHECK(!witty::load_session_file(std::filesystem::path(), loaded, error));
    CHECK(!witty::load_session_file(test_folder() / "nothing-here.txt", loaded, error));
    CHECK(!witty::save_session_file(std::filesystem::path(), one_tab(), error));
    std::filesystem::path path = test_folder() / "broken.txt";
    std::filesystem::create_directories(test_folder());
    {
        std::ofstream file(path, std::ios::binary);
        file << "garbage\n";
    }
    CHECK(!witty::load_session_file(path, loaded, error) && loaded.tabs.empty());
    std::filesystem::remove_all(test_folder());
    return 0;
}

int test_default_path_names_session_txt() {
    std::filesystem::path path = witty::default_session_path();
    CHECK(path.empty() || path.filename() == "session.txt");
    return 0;
}

}  // namespace

int main() {
    int failures = test_save_then_load_returns_the_same_session() + test_missing_empty_and_broken_files_are_refused() +
                   test_default_path_names_session_txt();
    return failures == 0 ? 0 : 1;
}
