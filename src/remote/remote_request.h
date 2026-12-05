// MODULE: remote/remote_request
// RESPONSIBILITY: Parse one request line of the remote control protocol into a validated struct.
// DEPENDS ON: layout/split_layout.h (SplitDirection)
// EXPOSES: RemoteCommand, TextExtent, LaunchPlace, RemoteRequest, kMaxRemoteLineBytes, parse_remote_request
#pragma once

#include <cstddef>
#include <string>

#include "layout/split_layout.h"

namespace witty {

constexpr size_t kMaxRemoteLineBytes = 64 * 1024;

enum class RemoteCommand {
    List,
    Ls,
    NewTab,
    SplitRight,
    SplitDown,
    ClosePane,
    SelectTab,
    SendText,
    GetText,
    SetTitle,
    FocusPane,
    CloseTab,
    ResizePane,
    Launch,
    SendKey,
    ShowWelcome
};

enum class TextExtent { Screen, Scrollback, All };
enum class LaunchPlace { Tab, Right, Down };

struct RemoteRequest {
    RemoteCommand command = RemoteCommand::List;
    int pane_id = 0;    // pane=N, 0 = the focused pane
    int tab_index = 0;  // index=N, 1-based, 0 = the active tab (select-tab requires it)
    std::string text;   // text=: send-text, set-title and launch; escapes already decoded
    std::string keys;   // keys=: send-key, key names separated by spaces
    TextExtent extent = TextExtent::Screen;       // get-text
    SplitDirection axis = SplitDirection::Right;  // resize-pane
    int amount_percent = 0;                       // resize-pane, -90..90
    LaunchPlace place = LaunchPlace::Tab;         // launch
    std::string cwd;                              // launch: folder for the new shell, percent-decoded
};

// Line format: `<command> [pane=N] [index=N] [extent=screen|scrollback|all] [axis=right|down]
// [amount=N] [where=tab|right|down] [cwd=<folder, %20 for a space>] [text=<rest of line>] [keys=<rest of line>]`, no trailing newline.
// text= and keys= take the rest of the line. Each command accepts only its own arguments; unknown
// commands, keys and values are rejected with a message in `error`, never guessed.
bool parse_remote_request(const std::string& line, RemoteRequest& request, std::string& error);

}  // namespace witty
