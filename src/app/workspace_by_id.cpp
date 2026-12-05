// MODULE: app/workspace_by_id
// RESPONSIBILITY: Workspace operations that name a pane or a tab (used by remote control).
// DEPENDS ON: app/workspace.h, app/workspace_tab.h
// EXPOSES: see workspace.h (focus_pane, resize_pane, tab_info)
#include "app/workspace.h"
#include "app/workspace_tab.h"

namespace witty {

namespace {

int tab_index_of_pane(const std::vector<std::unique_ptr<WorkspaceTab>>& tabs, int pane_id) {
    for (size_t index = 0; index < tabs.size(); ++index) {
        if (tabs[index]->panes.count(pane_id) != 0) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

}  // namespace

bool Workspace::focus_pane(int pane_id) {
    int index = tab_index_of_pane(tabs_, pane_id);
    if (index < 0) {
        return false;
    }
    active_tab_ = index;
    tabs_[static_cast<size_t>(index)]->focused_id = pane_id;
    return true;
}

bool Workspace::resize_pane(int pane_id, SplitDirection axis, float delta) {
    int index = tab_index_of_pane(tabs_, pane_id);
    if (index < 0) {
        return false;
    }
    WorkspaceTab& tab = *tabs_[static_cast<size_t>(index)];
    if (!tab.layout.resize(pane_id, axis, delta)) {
        return false;
    }
    apply_layout(tab);
    return true;
}

TabInfo Workspace::tab_info(int index) const {
    TabInfo info;
    if (index < 0 || index >= static_cast<int>(tabs_.size())) {
        return info;
    }
    const WorkspaceTab& tab = *tabs_[static_cast<size_t>(index)];
    info.title = tab_title(index);
    info.active = index == active_tab_;
    info.focused_pane_id = tab.focused_id;
    info.layout = tab.layout.shape();
    return info;
}

}  // namespace witty
