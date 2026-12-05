// MODULE: tests/fuzz_bytes
// RESPONSIBILITY: Deterministic pseudo-random bytes for fuzz-style tests (same seed = same bytes).
// DEPENDS ON: standard library
// EXPOSES: FuzzBytes
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace witty_test {

class FuzzBytes {
public:
    explicit FuzzBytes(std::uint64_t seed) : state_(seed) {}

    // splitmix64
    std::uint64_t next() {
        state_ += 0x9E3779B97F4A7C15ull;
        std::uint64_t value = state_;
        value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
        value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
        return value ^ (value >> 31);
    }

    std::uint64_t below(std::uint64_t limit) { return next() % limit; }

    // `length` bytes; with `favorites` set, about half of them come from that alphabet.
    std::string bytes(std::size_t length, const std::string& favorites = "") {
        std::string result;
        for (std::size_t index = 0; index < length; ++index) {
            bool favorite = !favorites.empty() && below(2) == 0;
            result += favorite ? favorites[below(favorites.size())] : static_cast<char>(below(256));
        }
        return result;
    }

private:
    std::uint64_t state_;
};

}  // namespace witty_test
