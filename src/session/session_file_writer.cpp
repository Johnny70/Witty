// MODULE: session/session_file_writer
// RESPONSIBILITY: Implementation of write_session_text.
// DEPENDS ON: session/session_file.h, text/percent_codec.h
// EXPOSES: see session_file.h
#include <cmath>

#include "session/session_file.h"
#include "text/percent_codec.h"

namespace witty {

namespace {

std::string field(const std::string& text) { return text.empty() ? "-" : percent_encode(text); }

void write_tree(const LayoutShape& shape, const std::vector<SavedPane>& panes, std::string& out) {
    if (shape.parts.size() != 2) {
        out += " P " + field(panes.at(static_cast<size_t>(shape.pane_id)).folder);
        return;
    }
    int permille = static_cast<int>(std::lround(shape.ratio * 1000.0f));
    out += std::string(" S ") + (shape.direction == SplitDirection::Right ? "R " : "D ") + std::to_string(permille);
    write_tree(shape.parts[0], panes, out);
    write_tree(shape.parts[1], panes, out);
}

}  // namespace

std::string write_session_text(const SavedSession& session) {
    std::string out = "witty-session 1\nactive " + std::to_string(session.active_tab) + "\n";
    for (const SavedTab& tab : session.tabs) {
        out += "tab " + std::to_string(tab.focused_pane) + " " + field(tab.title);
        write_tree(tab.shape, tab.panes, out);
        out += "\n";
    }
    return out;
}

}  // namespace witty
