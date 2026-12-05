// MODULE: app/workspace_layout
// RESPONSIBILITY: Editing the layout of the active tab: resize, layout cycle, zoom, swap, divider drag.
// DEPENDS ON: app/workspace.h, app/workspace_tab.h
// EXPOSES: see workspace.h (resize_focused, cycle_layout, toggle_zoom, swap_focused, divider drag)
#include <algorithm>

#include "app/workspace.h"
#include "app/workspace_tab.h"

namespace witty {

namespace {

constexpr int kDividerGrabMarginPixels = 2;  // the gap is thin: accept a press just beside it

Rect grabbed_area(const Rect& strip) {
    Rect area = strip;
    area.x -= kDividerGrabMarginPixels;
    area.y -= kDividerGrabMarginPixels;
    area.width += 2 * kDividerGrabMarginPixels;
    area.height += 2 * kDividerGrabMarginPixels;
    return area;
}

}  // namespace

WorkspaceTab* Workspace::active_tab_data() {
    if (tabs_.empty()) {
        return nullptr;
    }
    return tabs_[static_cast<size_t>(active_tab_)].get();
}

void Workspace::resize_focused(SplitDirection axis, float delta) {
    WorkspaceTab* tab = active_tab_data();
    if (tab == nullptr || tab->zoomed) {
        return;
    }
    if (tab->layout.resize(tab->focused_id, axis, delta)) {
        apply_layout(*tab);
    }
}

void Workspace::cycle_layout() {
    WorkspaceTab* tab = active_tab_data();
    if (tab == nullptr || tab->layout.pane_ids().size() < 2) {
        return;
    }
    tab->layout_kind = next_layout_kind(tab->layout_kind);
    tab->layout.arrange(tab->layout_kind);
    tab->zoomed = false;
    apply_layout(*tab);
}

void Workspace::toggle_zoom() {
    WorkspaceTab* tab = active_tab_data();
    if (tab == nullptr) {
        return;
    }
    if (!tab->zoomed && tab->layout.pane_ids().size() < 2) {
        return;  // nothing to zoom away from
    }
    tab->zoomed = !tab->zoomed;
    apply_layout(*tab);
}

void Workspace::swap_focused(int step) {
    WorkspaceTab* tab = active_tab_data();
    if (tab == nullptr || tab->zoomed) {
        return;
    }
    std::vector<int> order = tab->layout.pane_ids();
    int count = static_cast<int>(order.size());
    int current = static_cast<int>(std::find(order.begin(), order.end(), tab->focused_id) -
                                   order.begin());
    int other = order[static_cast<size_t>(((current + step) % count + count) % count)];
    if (tab->layout.swap_panes(tab->focused_id, other)) {
        apply_layout(*tab);
    }
}

bool Workspace::begin_divider_drag(int x, int y) {
    WorkspaceTab* tab = active_tab_data();
    if (tab == nullptr || tab->zoomed) {
        return false;
    }
    for (const Divider& divider : tab->layout.dividers(area_, kPaneGapPixels)) {
        if (grabbed_area(divider.strip).contains(x, y)) {
            dragged_divider_id_ = divider.id;
            return true;
        }
    }
    return false;
}

void Workspace::drag_divider_to(int x, int y) {
    WorkspaceTab* tab = active_tab_data();
    if (tab == nullptr || dragged_divider_id_ < 0) {
        return;
    }
    for (const Divider& divider : tab->layout.dividers(area_, kPaneGapPixels)) {
        if (divider.id != dragged_divider_id_) {
            continue;
        }
        bool horizontal = divider.direction == SplitDirection::Right;
        float offset = static_cast<float>(horizontal ? x - divider.parent.x : y - divider.parent.y);
        float room = static_cast<float>((horizontal ? divider.parent.width : divider.parent.height) -
                                        kPaneGapPixels);
        // the gap is centered under the pointer
        float first_share = (offset - static_cast<float>(kPaneGapPixels) / 2.0f) / std::max(1.0f, room);
        tab->layout.set_divider_share(divider.id, first_share);
        apply_layout(*tab);
        return;
    }
}

void Workspace::end_divider_drag() { dragged_divider_id_ = -1; }

bool Workspace::dragging_divider() const { return dragged_divider_id_ >= 0; }

}  // namespace witty
