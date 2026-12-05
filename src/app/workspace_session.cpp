// MODULE: app/workspace_session
// RESPONSIBILITY: Saving the tabs of a Workspace as a SavedSession and rebuilding them from one.
// DEPENDS ON: app/workspace.h, app/workspace_tab.h, session/session_file.h, session/osc7_path.h, log/log.h
// EXPOSES: see workspace.h (capture_session, restore_session)
#include <functional>
#include <map>

#include "app/workspace.h"
#include "app/workspace_tab.h"
#include "log/log.h"
#include "session/osc7_path.h"

namespace witty {

namespace {

// The same tree with every pane id replaced by `new_id(old id)`.
LayoutShape renumbered(const LayoutShape& shape, const std::function<int(int)>& new_id) {
    LayoutShape result = shape;
    if (shape.parts.empty()) {
        result.pane_id = new_id(shape.pane_id);
        return result;
    }
    result.parts.clear();
    for (const LayoutShape& part : shape.parts) {
        result.parts.push_back(renumbered(part, new_id));
    }
    return result;
}

}  // namespace

SavedSession Workspace::capture_session() const {
    SavedSession session;
    session.active_tab = active_tab_;
    for (const std::unique_ptr<WorkspaceTab>& tab : tabs_) {
        SavedTab saved;
        saved.title = tab->custom_title;
        std::map<int, int> index_of_pane;
        for (int pane_id : tab->layout.pane_ids()) {
            int index = static_cast<int>(saved.panes.size());
            index_of_pane[pane_id] = index;
            SavedPane pane;
            pane.folder = folder_from_osc7_path(tab->panes.at(pane_id)->session.screen().host_events().working_directory);
            saved.panes.push_back(pane);
        }
        saved.focused_pane = index_of_pane.at(tab->focused_id);
        saved.shape = renumbered(tab->layout.shape(), [&index_of_pane](int pane_id) { return index_of_pane.at(pane_id); });
        session.tabs.push_back(saved);
    }
    return session;
}

std::string Workspace::active_folder() const {
    if (tabs_.empty()) {
        return "";
    }
    const WorkspaceTab& tab = *tabs_.at(static_cast<size_t>(active_tab_));
    return folder_from_osc7_path(tab.panes.at(tab.focused_id)->session.screen().host_events().working_directory);
}

int Workspace::restore_session(const SavedSession& session, std::string& error) {
    int restored = 0;
    for (const SavedTab& saved : session.tabs) {
        std::vector<int> pane_id_of_index;
        for (size_t index = 0; index < saved.panes.size(); ++index) {
            pane_id_of_index.push_back(next_pane_id_++);
        }
        auto tab = std::make_unique<WorkspaceTab>(pane_id_of_index[0]);
        tab->layout = SplitLayout::from_shape(
            renumbered(saved.shape, [&pane_id_of_index](int index) { return pane_id_of_index.at(static_cast<size_t>(index)); }));
        for (size_t index = 0; index < saved.panes.size(); ++index) {
            std::unique_ptr<Pane> pane = create_pane(pane_id_of_index[index], area_, saved.panes[index].folder, shell_command_, error);
            if (pane == nullptr) {
                log_error("workspace", "session restore stopped after " + std::to_string(restored) + " tabs: " + error);
                for (auto& started : tab->panes) {
                    started.second->session.stop();
                }
                return restored;
            }
            tab->panes[pane_id_of_index[index]] = std::move(pane);
        }
        tab->focused_id = pane_id_of_index.at(static_cast<size_t>(saved.focused_pane));
        tab->custom_title = saved.title;
        apply_layout(*tab);
        tabs_.push_back(std::move(tab));
        ++restored;
    }
    if (restored > 0) {
        active_tab_ = static_cast<int>(tabs_.size()) - restored + session.active_tab;
    }
    return restored;
}

}  // namespace witty
