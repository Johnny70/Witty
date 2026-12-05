// MODULE: vt/keyboard_flags
// RESPONSIBILITY: The stack of Kitty keyboard protocol flags of one screen (CSI > u, CSI < u, CSI = u).
// DEPENDS ON: standard library
// EXPOSES: KeyboardFlags, KeyboardFlagsStack
#pragma once

#include <vector>

namespace witty {

// Bits of the progressive enhancement flags.
namespace KeyboardFlags {
constexpr int kDisambiguate = 1;
constexpr int kReportEventTypes = 2;
constexpr int kReportAlternateKeys = 4;  // accepted and stored; Witty does not send alternate keys
constexpr int kReportAllKeysAsEscapeCodes = 8;
constexpr int kReportAssociatedText = 16;
constexpr int kAll = 31;
}  // namespace KeyboardFlags

class KeyboardFlagsStack {
public:
    // The flags in force (0 when nothing was pushed).
    int flags() const;
    // Makes `flags` current and remembers the previous ones. At most 16 entries are kept; the oldest is dropped.
    void push(int flags);
    // Goes back `count` entries (at least one entry stays: flags 0).
    void pop(int count);
    // mode 1 = replace the current flags, 2 = add the given bits, 3 = remove the given bits; other modes are ignored.
    void set(int flags, int mode);
    void clear();

private:
    std::vector<int> stack_ = {0};  // the last entry is current
};

}  // namespace witty
