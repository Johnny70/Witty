// MODULE: app/remote_replies
// RESPONSIBILITY: Implementation of the workspace-describing remote replies.
// DEPENDS ON: app/remote_replies.h
// EXPOSES: see remote_replies.h
#include "app/remote_replies.h"

#include <cstdio>

#include "remote/json_text.h"

namespace witty {

namespace {

std::string ratio_text(float ratio) {
    char buffer[16] = {};
    std::snprintf(buffer, sizeof(buffer), "%.2f", static_cast<double>(ratio));
    return buffer;
}

std::string tree_json(const LayoutShape& shape) {
    if (shape.parts.empty()) {
        return "{\"pane\":" + std::to_string(shape.pane_id) + "}";
    }
    return std::string("{\"split\":\"") + (shape.direction == SplitDirection::Right ? "right" : "down") +
           "\",\"ratio\":" + ratio_text(shape.ratio) + ",\"first\":" + tree_json(shape.parts[0]) +
           ",\"second\":" + tree_json(shape.parts[1]) + "}";
}

void collect_pane_ids(const LayoutShape& shape, std::vector<int>& ids) {
    if (shape.parts.empty()) {
        ids.push_back(shape.pane_id);
        return;
    }
    collect_pane_ids(shape.parts[0], ids);
    collect_pane_ids(shape.parts[1], ids);
}

std::string pane_json(const Workspace& workspace, int pane_id) {
    const Pane* pane = workspace.find_pane(pane_id);
    if (pane == nullptr) {
        return "{\"id\":" + std::to_string(pane_id) + "}";
    }
    const Screen& screen = pane->session.screen();
    return "{\"id\":" + std::to_string(pane_id) + ",\"title\":" + json_quote(screen.host_events().title) +
           ",\"columns\":" + std::to_string(screen.columns()) + ",\"rows\":" + std::to_string(screen.rows()) + "}";
}

std::string tab_json(const Workspace& workspace, int index) {
    TabInfo info = workspace.tab_info(index);
    std::vector<int> pane_ids;
    collect_pane_ids(info.layout, pane_ids);
    std::string panes;
    for (size_t position = 0; position < pane_ids.size(); ++position) {
        panes += (position == 0 ? "" : ",") + pane_json(workspace, pane_ids[position]);
    }
    return "{\"index\":" + std::to_string(index + 1) + ",\"title\":" + json_quote(info.title) +
           ",\"active\":" + (info.active ? "true" : "false") +
           ",\"focused_pane\":" + std::to_string(info.focused_pane_id) + ",\"panes\":[" + panes +
           "],\"layout\":" + tree_json(info.layout) + "}";
}

}  // namespace

std::string list_reply(const Workspace& workspace) {
    std::string reply = "{\"ok\":true,\"tabs\":" + std::to_string(workspace.tab_count()) +
                        ",\"active_tab\":" + std::to_string(workspace.active_tab() + 1) + ",\"panes\":[";
    bool first = true;
    for (const PlacedPane& placed : workspace.placed_panes()) {
        const Screen& screen = placed.pane->session.screen();
        reply += first ? "" : ",";
        first = false;
        reply += "{\"id\":" + std::to_string(placed.pane->id) +
                 ",\"focused\":" + (placed.focused ? "true" : "false") +
                 ",\"columns\":" + std::to_string(screen.columns()) +
                 ",\"rows\":" + std::to_string(screen.rows()) + "}";
    }
    return reply + "]}";
}

std::string ls_reply(const Workspace& workspace) {
    std::string reply = "{\"ok\":true,\"active_tab\":" + std::to_string(workspace.active_tab() + 1) + ",\"tabs\":[";
    for (int index = 0; index < workspace.tab_count(); ++index) {
        reply += (index == 0 ? "" : ",") + tab_json(workspace, index);
    }
    return reply + "]}";
}

std::string pane_reply(const Workspace& workspace) {
    Pane* focused = workspace.focused_pane();
    if (focused == nullptr) {
        return "{\"ok\":true}";
    }
    return "{\"ok\":true,\"pane\":" + std::to_string(focused->id) + "}";
}

}  // namespace witty
