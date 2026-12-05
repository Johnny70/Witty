// MODULE: app/remote_replies
// RESPONSIBILITY: Build the JSON replies of the remote commands that describe the workspace.
// DEPENDS ON: app/workspace.h, remote/json_text.h
// EXPOSES: list_reply, ls_reply, pane_reply
#pragma once

#include <string>

#include "app/workspace.h"

namespace witty {

// {"ok":true,"tabs":N,"active_tab":I,"panes":[{"id":..,"focused":..,"columns":..,"rows":..}]} (active tab's panes)
std::string list_reply(const Workspace& workspace);

// {"ok":true,"active_tab":I,"tabs":[{"index":..,"title":..,"active":..,"focused_pane":..,
//   "panes":[{"id":..,"title":..,"columns":..,"rows":..}],"layout":TREE}]}
// TREE is {"pane":ID} for a leaf and {"split":"right"|"down","ratio":R,"first":TREE,"second":TREE} for a split.
std::string ls_reply(const Workspace& workspace);

// {"ok":true} or {"ok":true,"pane":ID} for the focused pane when there is one.
std::string pane_reply(const Workspace& workspace);

}  // namespace witty
