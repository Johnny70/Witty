// MODULE: app/remote_executor
// RESPONSIBILITY: Implementation of execute_remote_line: run one parsed request against the Workspace.
// DEPENDS ON: app/remote_executor.h, app/remote_replies.h, app/remote_keys.h, app/pane_text.h
// EXPOSES: see remote_executor.h
#include "app/remote_executor.h"

#include "app/remote_keys.h"
#include "app/remote_replies.h"
#include "app/pane_text.h"
#include "log/log.h"
#include "remote/json_text.h"
#include "remote/remote_request.h"

namespace witty {

namespace {

constexpr float kPercentToShare = 0.01f;

Pane* pane_for_request(const Workspace& workspace, const RemoteRequest& request, std::string& error) {
    Pane* pane = request.pane_id == 0 ? workspace.focused_pane() : workspace.find_pane(request.pane_id);
    if (pane == nullptr) {
        error = request.pane_id == 0 ? "there is no focused pane" : "no pane with that id";
    }
    return pane;
}

// The 0-based tab a request names (index=N is 1-based, absent = the active tab); -1 with `error` set.
int tab_for_request(const Workspace& workspace, const RemoteRequest& request, std::string& error) {
    int index = request.tab_index == 0 ? workspace.active_tab() : request.tab_index - 1;
    if (workspace.tab_count() == 0 || index >= workspace.tab_count()) {
        error = "no tab with that index";
        return -1;
    }
    return index;
}

std::string run_launch(Workspace& workspace, const RemoteRequest& request, std::string& error) {
    std::string start_error;
    bool started = false;
    if (request.place == LaunchPlace::Tab || workspace.tab_count() == 0) {
        started = workspace.open_tab(start_error, request.cwd);
    } else {
        started = workspace.split_focused(
            request.place == LaunchPlace::Right ? SplitDirection::Right : SplitDirection::Down, start_error, request.cwd);
    }
    if (!started) {
        error = start_error.empty() ? "the pane cannot be split" : start_error;
        return "";
    }
    if (!request.text.empty()) {
        workspace.focused_pane()->session.send_input(request.text + "\r");
    }
    return pane_reply(workspace);
}

std::string run_pane_command(Workspace& workspace, const RemoteRequest& request, std::string& error) {
    if (request.command == RemoteCommand::FocusPane) {
        if (!workspace.focus_pane(request.pane_id)) {
            error = "no pane with that id";
            return "";
        }
        return "{\"ok\":true}";
    }
    Pane* pane = pane_for_request(workspace, request, error);
    if (pane == nullptr) {
        return "";
    }
    if (request.command == RemoteCommand::ResizePane) {
        float delta = static_cast<float>(request.amount_percent) * kPercentToShare;
        if (!workspace.resize_pane(pane->id, request.axis, delta)) {
            error = "the pane has no split on that axis";
            return "";
        }
        return "{\"ok\":true}";
    }
    if (request.command == RemoteCommand::SendKey) {
        std::string bytes;
        if (!keys_to_bytes(request.keys, pane->session.screen().application_cursor_keys(), bytes, error)) {
            return "";
        }
        pane->session.send_input(bytes);
        return "{\"ok\":true}";
    }
    if (request.command == RemoteCommand::SendText) {
        pane->session.send_input(request.text);
        return "{\"ok\":true}";
    }
    return "{\"ok\":true,\"pane\":" + std::to_string(pane->id) +
           ",\"text\":" + json_quote(pane_text(pane->session.screen(), request.extent)) + "}";
}

std::string run_tab_command(Workspace& workspace, const RemoteRequest& request, std::string& error) {
    int index = tab_for_request(workspace, request, error);
    if (index < 0) {
        return "";
    }
    if (request.command == RemoteCommand::SelectTab) {
        workspace.select_tab(index);
    } else if (request.command == RemoteCommand::SetTitle) {
        workspace.set_tab_title(index, request.text);
    } else {
        workspace.close_tab(index);
    }
    return "{\"ok\":true}";
}

std::string run_request(Workspace& workspace, const RemoteRequest& request, std::string& error) {
    std::string start_error;
    switch (request.command) {
        case RemoteCommand::List:
            return list_reply(workspace);
        case RemoteCommand::Ls:
            return ls_reply(workspace);
        case RemoteCommand::NewTab:
            if (!workspace.open_tab(start_error)) {
                error = start_error;
                return "";
            }
            return pane_reply(workspace);
        case RemoteCommand::ShowWelcome:
            if (!workspace.open_welcome_tab(start_error)) {
                error = start_error;
                return "";
            }
            return pane_reply(workspace);
        case RemoteCommand::SplitRight:
        case RemoteCommand::SplitDown: {
            SplitDirection direction =
                request.command == RemoteCommand::SplitRight ? SplitDirection::Right : SplitDirection::Down;
            if (!workspace.split_focused(direction, start_error)) {
                error = start_error.empty() ? "the pane cannot be split" : start_error;
                return "";
            }
            return pane_reply(workspace);
        }
        case RemoteCommand::ClosePane: {
            Pane* focused = workspace.focused_pane();
            if (focused == nullptr || (request.pane_id != 0 && request.pane_id != focused->id)) {
                error = "only the focused pane can be closed";
                return "";
            }
            workspace.close_focused_pane();
            return "{\"ok\":true}";
        }
        case RemoteCommand::Launch:
            return run_launch(workspace, request, error);
        case RemoteCommand::SelectTab:
        case RemoteCommand::SetTitle:
        case RemoteCommand::CloseTab:
            return run_tab_command(workspace, request, error);
        case RemoteCommand::FocusPane:
        case RemoteCommand::ResizePane:
        case RemoteCommand::SendKey:
        case RemoteCommand::SendText:
        case RemoteCommand::GetText:
            return run_pane_command(workspace, request, error);
    }
    error = "unhandled command";
    return "";
}

}  // namespace

std::string execute_remote_line(Workspace& workspace, const std::string& line) {
    RemoteRequest request;
    std::string error;
    if (!parse_remote_request(line, request, error)) {
        log_error("remote", "rejected request: " + error);
        return json_error_reply(error);
    }
    std::string reply = run_request(workspace, request, error);
    if (reply.empty()) {
        log_error("remote", "request failed: " + error);
        return json_error_reply(error);
    }
    return reply;
}

}  // namespace witty
