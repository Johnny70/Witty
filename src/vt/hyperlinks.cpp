// MODULE: vt/hyperlinks
// RESPONSIBILITY: Implementation of HyperlinkTable.
// DEPENDS ON: vt/hyperlinks.h
// EXPOSES: see hyperlinks.h
#include "vt/hyperlinks.h"

namespace witty {

namespace {

const std::string kNoUri;

bool has_control_character(const std::string& text) {
    for (char character : text) {
        unsigned char byte = static_cast<unsigned char>(character);
        if (byte < 0x20 || byte == 0x7F) {
            return true;
        }
    }
    return false;
}

}  // namespace

std::uint32_t HyperlinkTable::intern(const std::string& uri, const std::string& explicit_id) {
    if (uri.empty() || uri.size() > kMaxHyperlinkBytes || has_control_character(uri)) {
        return 0;
    }
    std::string key = explicit_id + '\0' + uri;
    auto found = ids_by_key_.find(key);
    if (found != ids_by_key_.end()) {
        return found->second;
    }
    if (uris_.size() >= kMaxHyperlinks) {
        return 0;
    }
    uris_.push_back(uri);
    std::uint32_t id = static_cast<std::uint32_t>(uris_.size());
    ids_by_key_[key] = id;
    return id;
}

const std::string& HyperlinkTable::uri(std::uint32_t id) const {
    if (id == 0 || id > uris_.size()) {
        return kNoUri;
    }
    return uris_[id - 1];
}

}  // namespace witty
