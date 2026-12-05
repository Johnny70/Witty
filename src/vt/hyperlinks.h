// MODULE: vt/hyperlinks
// RESPONSIBILITY: Bounded table of OSC 8 hyperlink targets; cells refer to them by id.
// DEPENDS ON: standard library
// EXPOSES: HyperlinkTable, kMaxHyperlinks, kMaxHyperlinkBytes
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace witty {

constexpr size_t kMaxHyperlinks = 4096;
constexpr size_t kMaxHyperlinkBytes = 2048;

// Ids start at 1; 0 means "no link". Ids are never reused, so a cell in the scrollback never
// points at a different link than the one it was written with.
class HyperlinkTable {
public:
    // Returns the id of (`explicit_id`, `uri`), adding it when new. Returns 0 when `uri` is empty,
    // longer than kMaxHyperlinkBytes, contains a control character, or the table is full.
    std::uint32_t intern(const std::string& uri, const std::string& explicit_id);
    // The target of `id`, or an empty string for 0 and unknown ids.
    const std::string& uri(std::uint32_t id) const;

private:
    std::vector<std::string> uris_;  // uris_[id - 1]
    std::map<std::string, std::uint32_t> ids_by_key_;
};

}  // namespace witty
