// MODULE: vt/control_codes
// RESPONSIBILITY: Named C0 control bytes used by the parser files.
// DEPENDS ON: standard library
// EXPOSES: kEscape, kBell
#pragma once

#include <cstdint>

namespace witty {

constexpr std::uint8_t kEscape = 0x1B;
constexpr std::uint8_t kBell = 0x07;

}  // namespace witty
