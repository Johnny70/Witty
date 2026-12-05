// MODULE: app/workspace_tabs
// RESPONSIBILITY: Editing the list of tabs: close, reorder, rename, move a pane into its own tab.
// DEPENDS ON: app/workspace.h, app/workspace_tab.h
// EXPOSES: see workspace.h (close_tab, move_tab, set_tab_title, move_focused_pane_to_new_tab)
#include <algorithm>
#include <utility>

#include "app/workspace.h"
#include "app/workspace_tab.h"

namespace witty {

void Workspace::close_tab(int index) {
    if (index < 0 || index >= static_cast<int>(tabs_.size())) {
        return;
    }
    for (auto& entry : tabs_[static_cast<size_t>(index)]->panes) {
        entry.second->session.stop();
    }
    tabs_.erase(tabs_.begin() + index);
    if (index < active_tab_) {
        --active_tab_;
    }
    active_tab_ = std::clamp(active_tab_, 0, std::max(0, static_cast<int>(tabs_.size()) - 1));
}

void Workspace::move_tab(int from_index, int to_index) {
    int count = static_cast<int>(tabs_.size());
    if (from_index < 0 || from_index >= count || to_index < 0 || to_index >= count ||
        from_index == to_index) {
        return;
    }
    WorkspaceTab* active = tabs_[static_cast<size_t>(active_tab_)].get();
    std::unique_ptr<WorkspaceTab> moved = std::move(tabs_[static_cast<size_t>(from_index)]);
    tabs_.erase(tabs_.begin() + from_index);
    tabs_.insert(tabs_.begin() + to_index, std::move(moved));
    for (int index = 0; index < count; ++index) {
        if (tabs_[static_cast<size_t>(index)].get() == active) {
            active_tab_ = index;
        }
    }
}

void Workspace::set_tab_title(int index, const std::string& title) {
    if (index >= 0 && index < static_cast<int>(tabs_.size())) {
        tabs_[static_cast<size_t>(index)]->custom_title = title;
    }
}

bool Workspace::move_focused_pane_to_new_tab() {
    WorkspaceTab* tab = active_tab_data();
    if (tab == nullptr || tab->panes.size() < 2) {
        return false;
    }
    int pane_id = tab->focused_id;
    std::vector<int> order = tab->layout.pane_ids();
    size_t position = static_cast<size_t>(std::find(order.begin(), order.end(), pane_id) - order.begin());
    tab->layout.remove(pane_id);
    std::unique_ptr<Pane> pane = std::move(tab->panes.at(pane_id));
    tab->panes.erase(pane_id);
    std::vector<int> remaining = tab->layout.pane_ids();
    tab->focused_id = remaining[std::min(position, remaining.size() - 1)];
    tab->zoomed = false;
    apply_layout(*tab);

    auto moved_tab = std::make_unique<WorkspaceTab>(pane_id);
    moved_tab->panes[pane_id] = std::move(pane);
    apply_layout(*moved_tab);
    tabs_.push_back(std::move(moved_tab));
    active_tab_ = static_cast<int>(tabs_.size()) - 1;
    return true;
}

}  // namespace witty
