// MODULE: app/search_state
// RESPONSIBILITY: Implementation of SearchState.
// DEPENDS ON: app/search_state.h, vt/utf8_decoder.h
// EXPOSES: see search_state.h
#include "app/search_state.h"

#include <vector>

#include "vt/utf8_decoder.h"

namespace witty {

namespace {

constexpr size_t kMaxQueryBytes = 200;

bool is_arrow(const std::string& bytes, char final_byte) {
    return bytes == std::string("\x1b[") + final_byte || bytes == std::string("\x1bO") + final_byte;
}

}  // namespace

bool SearchState::active() const { return active_; }

void SearchState::begin() {
    active_ = true;
    query_.clear();
    match_.reset();
}

void SearchState::end() { active_ = false; }

SearchAction SearchState::on_input(const std::string& bytes) {
    if (bytes == "\r") {
        return SearchAction::FindOlder;
    }
    if (bytes == "\x1b") {
        return SearchAction::Close;
    }
    if (is_arrow(bytes, 'A')) {
        return SearchAction::FindOlder;
    }
    if (is_arrow(bytes, 'B')) {
        return SearchAction::FindNewer;
    }
    if (bytes == "\x7f" || bytes == "\b") {
        while (!query_.empty() && (static_cast<unsigned char>(query_.back()) & 0xC0) == 0x80) {
            query_.pop_back();  // UTF-8 continuation bytes
        }
        if (query_.empty()) {
            return SearchAction::None;
        }
        query_.pop_back();
        return SearchAction::QueryChanged;
    }
    bool printable = !bytes.empty() && static_cast<unsigned char>(bytes[0]) >= 0x20 && bytes[0] != 0x7f;
    if (printable && query_.size() + bytes.size() <= kMaxQueryBytes) {
        query_ += bytes;
        return SearchAction::QueryChanged;
    }
    return SearchAction::None;
}

const std::string& SearchState::query() const { return query_; }

std::u32string SearchState::query_codepoints() const {
    Utf8Decoder decoder;
    std::vector<char32_t> codepoints;
    for (char byte : query_) {
        decoder.feed(static_cast<std::uint8_t>(byte), codepoints);
    }
    return std::u32string(codepoints.begin(), codepoints.end());
}

const std::optional<TextMatch>& SearchState::match() const { return match_; }

void SearchState::set_match(const std::optional<TextMatch>& match) { match_ = match; }

std::string SearchState::prompt() const {
    std::string text = "Search: " + query_ + "_";
    if (!query_.empty() && !match_.has_value()) {
        text += "   (not found)";
    }
    return text;
}

}  // namespace witty
