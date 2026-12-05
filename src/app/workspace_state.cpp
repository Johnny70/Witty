// MODULE: app/workspace_state
// RESPONSIBILITY: Workspace focus, tab selection, shell output processing and queries.
// DEPENDS ON: app/workspace.h, app/workspace_tab.h
// EXPOSES: see workspace.h
#include <algorithm>

#include "app/workspace.h"
#include "app/workspace_tab.h"

namespace witty {

const Theme& Workspace::theme() const { return config_.theme; }

void Workspace::select_tab(int index) {
    if (index >= 0 && index < static_cast<int>(tabs_.size())) {
        active_tab_ = index;
    }
}

void Workspace::select_tab_relative(int step) {
    int count = static_cast<int>(tabs_.size());
    if (count > 0) {
        active_tab_ = ((active_tab_ + step) % count + count) % count;
    }
}

void Workspace::focus_pane_relative(int step) {
    if (tabs_.empty()) {
        return;
    }
    WorkspaceTab& tab = *tabs_[static_cast<size_t>(active_tab_)];
    std::vector<int> order = tab.layout.pane_ids();
    int count = static_cast<int>(order.size());
    int current = static_cast<int>(std::find(order.begin(), order.end(), tab.focused_id) -
                                   order.begin());
    tab.focused_id = order[static_cast<size_t>(((current + step) % count + count) % count)];
    if (tab.zoomed) {
        apply_layout(tab);  // the zoom follows the focus
    }
}

Pane* Workspace::focus_pane_at(int x, int y) {
    if (tabs_.empty()) {
        return nullptr;
    }
    WorkspaceTab& tab = *tabs_[static_cast<size_t>(active_tab_)];
    for (const PaneRect& placed : tab.rects) {
        if (placed.rect.contains(x, y)) {
            tab.focused_id = placed.pane_id;
            return tab.panes.at(placed.pane_id).get();
        }
    }
    return nullptr;
}

bool Workspace::process_output() {
    bool changed = false;
    for (size_t index = 0; index < tabs_.size();) {
        WorkspaceTab& tab = *tabs_[index];
        std::vector<int> exited_ids;
        for (auto& entry : tab.panes) {
            Pane& pane = *entry.second;
            bool exited = pane.session.exited();  // read first: all its output is queued already
            if (pane.session.process_pending_output()) {
                pane.interaction.on_screen_changed(pane.session.screen());
                changed = true;
            }
            if (exited) {
                exited_ids.push_back(entry.first);
            }
        }
        bool tab_removed = false;
        for (int pane_id : exited_ids) {
            changed = true;
            tab_removed = remove_pane(index, pane_id);
            if (tab_removed) {
                break;
            }
        }
        if (!tab_removed) {
            ++index;
        }
    }
    return changed;
}

void Workspace::stop_all() {
    for (auto& tab : tabs_) {
        for (auto& entry : tab->panes) {
            entry.second->session.stop();
        }
    }
}

std::string Workspace::tab_title(int index) const {
    if (index < 0 || index >= static_cast<int>(tabs_.size())) {
        return std::string();
    }
    const WorkspaceTab& tab = *tabs_[static_cast<size_t>(index)];
    if (!tab.custom_title.empty()) {
        return tab.custom_title;
    }
    return tab.panes.at(tab.focused_id)->session.screen().host_events().title;
}

std::optional<std::string> Workspace::take_clipboard_write() {
    for (auto& tab : tabs_) {
        for (auto& entry : tab->panes) {
            std::optional<std::string> text = entry.second->session.take_clipboard_write();
            if (text.has_value()) {
                return text;
            }
        }
    }
    return std::nullopt;
}

int Workspace::take_bell_count() {
    int total = 0;
    for (auto& tab : tabs_) {
        for (auto& entry : tab->panes) {
            total += entry.second->session.take_bell_count();
        }
    }
    return total;
}

bool Workspace::empty() const { return tabs_.empty(); }
int Workspace::tab_count() const { return static_cast<int>(tabs_.size()); }
int Workspace::active_tab() const { return active_tab_; }

Pane* Workspace::focused_pane() const {
    if (tabs_.empty()) {
        return nullptr;
    }
    const WorkspaceTab& tab = *tabs_[static_cast<size_t>(active_tab_)];
    return tab.panes.at(tab.focused_id).get();
}

Pane* Workspace::find_pane(int pane_id) const {
    for (const auto& tab : tabs_) {
        auto found = tab->panes.find(pane_id);
        if (found != tab->panes.end()) {
            return found->second.get();
        }
    }
    return nullptr;
}

std::vector<PlacedPane> Workspace::placed_panes() const {
    std::vector<PlacedPane> placed;
    if (tabs_.empty()) {
        return placed;
    }
    const WorkspaceTab& tab = *tabs_[static_cast<size_t>(active_tab_)];
    for (const PaneRect& entry : tab.rects) {
        placed.push_back({tab.panes.at(entry.pane_id).get(), entry.rect,
                          entry.pane_id == tab.focused_id});
    }
    return placed;
}

}  // namespace witty
