// MODULE: session/session_file
// RESPONSIBILITY: The saved state of a window (tabs, splits, folders) and its text file format.
// DEPENDS ON: layout/split_layout.h, text/percent_codec.h
// EXPOSES: SavedPane, SavedTab, SavedSession, limits, write_session_text, parse_session_text
#pragma once

#include <string>
#include <vector>

#include "layout/split_layout.h"

namespace witty {

constexpr size_t kMaxSessionFileBytes = 256 * 1024;
constexpr int kMaxSavedTabs = 64;
constexpr int kMaxSavedPanesPerTab = 64;
constexpr int kMaxSavedTitleBytes = 256;
constexpr int kMaxSavedFolderBytes = 1024;

struct SavedPane {
    std::string folder;  // UTF-8 path with '/' or '\'; empty = unknown
};

// `shape` is the split tree; the pane_id of each leaf is an index into `panes`, and the indexes are
// 0..n-1, each used once. `focused_pane` is such an index.
struct SavedTab {
    std::string title;  // the name the user gave the tab; empty = follow the program
    int focused_pane = 0;
    LayoutShape shape;
    std::vector<SavedPane> panes;
};

struct SavedSession {
    int active_tab = 0;
    std::vector<SavedTab> tabs;
};

// Text format, one tab per line, trees in prefix order (all text percent-encoded, "-" = empty):
//   witty-session 1
//   active <tab index>
//   tab <focused pane> <title> <tree>        tree = "S R|D <share in 1/1000> <tree> <tree>" | "P <folder>"
std::string write_session_text(const SavedSession& session);

// Returns false and fills `error` (nothing is guessed) when the text breaks the format or a limit,
// or when a tab, pane index, share or direction is invalid. `session` is empty on failure.
bool parse_session_text(const std::string& text, SavedSession& session, std::string& error);

}  // namespace witty
