// MODULE: session/session_file_reader
// RESPONSIBILITY: Implementation of parse_session_text (strict: any deviation is an error).
// DEPENDS ON: session/session_file.h, text/percent_codec.h
// EXPOSES: see session_file.h
#include <sstream>

#include "session/session_file.h"
#include "text/percent_codec.h"

namespace witty {

namespace {

constexpr int kMinSharePermille = 100;
constexpr int kMaxSharePermille = 900;
constexpr int kMaxNumberDigits = 6;

// Reads the tokens of one line, one at a time.
class Tokens {
public:
    explicit Tokens(const std::string& line) {
        std::istringstream stream(line);
        std::string token;
        while (stream >> token) {
            tokens_.push_back(token);
        }
    }
    bool next(std::string& token) {
        if (position_ >= tokens_.size()) {
            return false;
        }
        token = tokens_[position_++];
        return true;
    }
    bool at_end() const { return position_ >= tokens_.size(); }

private:
    std::vector<std::string> tokens_;
    size_t position_ = 0;
};

bool to_number(const std::string& text, int& value) {
    if (text.empty() || text.size() > kMaxNumberDigits) {
        return false;
    }
    int result = 0;
    for (char digit : text) {
        if (digit < '0' || digit > '9') {
            return false;
        }
        result = result * 10 + (digit - '0');
    }
    value = result;
    return true;
}

bool to_text(const std::string& token, int max_bytes, std::string& text) {
    text.clear();
    if (token == "-") {
        return true;
    }
    return percent_decode(token, text) && static_cast<int>(text.size()) <= max_bytes && !text.empty();
}

bool read_tree(Tokens& tokens, SavedTab& tab, LayoutShape& shape, std::string& error) {
    std::string kind;
    if (!tokens.next(kind)) {
        error = "tree ends too early";
        return false;
    }
    if (kind == "P") {
        std::string folder_token;
        SavedPane pane;
        if (static_cast<int>(tab.panes.size()) >= kMaxSavedPanesPerTab || !tokens.next(folder_token) ||
            !to_text(folder_token, kMaxSavedFolderBytes, pane.folder)) {
            error = "bad pane entry";
            return false;
        }
        shape.pane_id = static_cast<int>(tab.panes.size());
        tab.panes.push_back(pane);
        return true;
    }
    std::string direction;
    std::string share;
    int permille = 0;
    if (kind != "S" || !tokens.next(direction) || (direction != "R" && direction != "D") || !tokens.next(share) ||
        !to_number(share, permille) || permille < kMinSharePermille || permille > kMaxSharePermille) {
        error = "bad split entry";
        return false;
    }
    shape.direction = direction == "R" ? SplitDirection::Right : SplitDirection::Down;
    shape.ratio = static_cast<float>(permille) / 1000.0f;
    shape.parts.resize(2);
    return read_tree(tokens, tab, shape.parts[0], error) && read_tree(tokens, tab, shape.parts[1], error);
}

bool read_tab(const std::string& line, SavedTab& tab, std::string& error) {
    Tokens tokens(line);
    std::string word;
    std::string focused;
    std::string title;
    tokens.next(word);  // "tab", already checked by the caller
    if (!tokens.next(focused) || !to_number(focused, tab.focused_pane) || !tokens.next(title) ||
        !to_text(title, kMaxSavedTitleBytes, tab.title)) {
        error = "bad tab line";
        return false;
    }
    if (!read_tree(tokens, tab, tab.shape, error)) {
        return false;
    }
    if (!tokens.at_end() || tab.focused_pane >= static_cast<int>(tab.panes.size())) {
        error = "bad tab line: extra text or focused pane out of range";
        return false;
    }
    return true;
}

bool read_header(std::istringstream& stream, SavedSession& session, std::string& error) {
    std::string line;
    if (!std::getline(stream, line) || line != "witty-session 1") {
        error = "not a witty session file of version 1";
        return false;
    }
    if (!std::getline(stream, line) || line.compare(0, 7, "active ") != 0 || !to_number(line.substr(7), session.active_tab)) {
        error = "missing active tab line";
        return false;
    }
    return true;
}

}  // namespace

bool parse_session_text(const std::string& text, SavedSession& session, std::string& error) {
    session = SavedSession{};
    if (text.size() > kMaxSessionFileBytes) {
        error = "session file too large";
        return false;
    }
    std::istringstream stream(text);
    std::string line;
    bool ok = read_header(stream, session, error);
    while (ok && std::getline(stream, line)) {
        if (line.empty()) {
            continue;
        }
        SavedTab tab;
        ok = line.compare(0, 4, "tab ") == 0 && static_cast<int>(session.tabs.size()) < kMaxSavedTabs &&
             read_tab(line, tab, error);
        if (ok) {
            session.tabs.push_back(tab);
        } else if (error.empty()) {
            error = "unexpected line or too many tabs";
        }
    }
    if (ok && (session.tabs.empty() || session.active_tab >= static_cast<int>(session.tabs.size()))) {
        error = "no tabs, or the active tab does not exist";
        ok = false;
    }
    if (!ok) {
        session = SavedSession{};
    }
    return ok;
}

}  // namespace witty
