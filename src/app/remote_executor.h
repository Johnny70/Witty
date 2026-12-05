// MODULE: app/remote_executor
// RESPONSIBILITY: Run one remote control request line against the Workspace and build the JSON reply.
// DEPENDS ON: app/workspace.h, remote/remote_request.h, remote/json_text.h, vt/utf8_encoder.h, log/log.h
// EXPOSES: execute_remote_line
#pragma once

#include <string>

#include "app/workspace.h"

namespace witty {

// UI thread only. Always returns one line of JSON without a newline: {"ok":true,...} or
// {"ok":false,"error":"..."}. Rejected and failed requests are logged.
//   list        -> {"ok":true,"tabs":N,"active_tab":I,"panes":[{"id":..,"focused":..,"columns":..,"rows":..}]}
//   get-text    -> {"ok":true,"pane":ID,"text":"..."} (visible screen, rows joined by \n)
//   other       -> {"ok":true} (new-tab and split-* also return "pane":ID of the focused pane)
std::string execute_remote_line(Workspace& workspace, const std::string& line);

}  // namespace witty
