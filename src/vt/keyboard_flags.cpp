// MODULE: vt/keyboard_flags
// RESPONSIBILITY: Implementation of KeyboardFlagsStack.
// DEPENDS ON: vt/keyboard_flags.h
// EXPOSES: see keyboard_flags.h
#include "vt/keyboard_flags.h"

#include <algorithm>

namespace witty {

namespace {
constexpr size_t kMaxStackEntries = 16;
}  // namespace

int KeyboardFlagsStack::flags() const { return stack_.back(); }

void KeyboardFlagsStack::push(int flags) {
    stack_.push_back(flags & KeyboardFlags::kAll);
    if (stack_.size() > kMaxStackEntries) {
        stack_.erase(stack_.begin());
    }
}

void KeyboardFlagsStack::pop(int count) {
    size_t removable = stack_.size() - 1;
    size_t wanted = count < 1 ? 1 : static_cast<size_t>(count);
    stack_.resize(stack_.size() - std::min(removable, wanted));
    if (wanted > removable) {
        stack_.back() = 0;  // popping more than was pushed ends at the default
    }
}

void KeyboardFlagsStack::set(int flags, int mode) {
    int bits = flags & KeyboardFlags::kAll;
    if (mode == 1) {
        stack_.back() = bits;
    } else if (mode == 2) {
        stack_.back() |= bits;
    } else if (mode == 3) {
        stack_.back() &= ~bits;
    }
}

void KeyboardFlagsStack::clear() { stack_.assign(1, 0); }

}  // namespace witty
