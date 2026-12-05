// MODULE: app/application_last_folder
// RESPONSIBILITY: Application::use_last_folder_as_start and remember_last_folder, starting where the user last stood.
// DEPENDS ON: app/application.h, app/last_folder_store.h, app/workspace.h
// EXPOSES: see application.h
#include "app/application.h"

#include "app/last_folder_store.h"

namespace witty {

void Application::use_last_folder_as_start() {
    if (!start_directory_.empty()) {
        return;  // --cwd wins
    }
    start_directory_ = load_last_folder(default_last_folder_path());
    remembered_folder_ = start_directory_;
}

void Application::remember_last_folder() {
    std::string folder = workspace_->active_folder();
    if (folder.empty() || folder == remembered_folder_) {
        return;
    }
    remembered_folder_ = folder;  // set before saving: a failed save is logged once, not on every tick
    std::string error;
    save_last_folder(default_last_folder_path(), folder, error);
}

}  // namespace witty
