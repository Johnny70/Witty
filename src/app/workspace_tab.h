// MODULE: app/workspace_tab
// RESPONSIBILITY: The data of one tab: its split layout, panes and focused pane.
// DEPENDS ON: app/pane.h, layout/split_layout.h
// EXPOSES: WorkspaceTab
#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "app/pane.h"
#include "layout/split_layout.h"

namespace witty {

struct WorkspaceTab {
    explicit WorkspaceTab(int first_pane_id) : layout(first_pane_id), focused_id(first_pane_id) {}

    SplitLayout layout;
    std::map<int, std::unique_ptr<Pane>> panes;
    std::vector<PaneRect> rects;
    int focused_id;
    std::string custom_title;  // set by the user; wins over the title the program sets
    LayoutKind layout_kind = LayoutKind::Vertical;  // the last one chosen with cycle_layout; Tall comes first
    bool zoomed = false;  // only the focused pane is shown, using the whole area
};

}  // namespace witty
