// MODULE: app/last_folder_store
// RESPONSIBILITY: Implementation of the last-folder file, stored as a session with one tab and one pane.
// DEPENDS ON: app/last_folder_store.h, app/session_store.h, paths/app_data_folder.h
// EXPOSES: see last_folder_store.h
#include "app/last_folder_store.h"

#include "app/session_store.h"
#include "paths/app_data_folder.h"
#include "session/session_file.h"

namespace witty {

std::filesystem::path default_last_folder_path() {
    return app_state_file_path(L"last_folder.txt");
}

bool save_last_folder(const std::filesystem::path& path, const std::string& folder, std::string& error) {
    SavedPane pane;
    pane.folder = folder;
    SavedTab tab;
    tab.panes.push_back(pane);
    SavedSession session;
    session.tabs.push_back(tab);
    return save_session_file(path, session, error);
}

std::string load_last_folder(const std::filesystem::path& path) {
    SavedSession session;
    std::string error;
    if (!load_session_file(path, session, error)) {
        return "";  // missing is logged as info, a broken file as an error, by the session store
    }
    if (session.tabs.size() != 1 || session.tabs[0].panes.size() != 1) {
        return "";
    }
    return session.tabs[0].panes[0].folder;
}

}  // namespace witty
