// MODULE: render/rain_geometry
// RESPONSIBILITY: Implementation of the Matrix rain geometry.
// DEPENDS ON: render/rain_geometry.h
// EXPOSES: see rain_geometry.h
#include "render/rain_geometry.h"

#include <cmath>

namespace witty {

namespace {

constexpr int kMinTrail = 6;
constexpr int kTrailSpread = 20;  // trail is 6..25 cells
constexpr float kMinSpeed = 6.0f;
constexpr float kSpeedSpread = 14.0f;  // 6..20 rows per second
constexpr int kKatakanaCount = 45;     // U+FF71 ... U+FF9D
constexpr wchar_t kFirstKatakana = 0xFF71;
constexpr int kDigitCount = 10;
constexpr std::uint64_t kGlyphChangeMs = 250;

std::uint32_t mix(std::uint32_t value) {
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    value ^= value >> 16;
    return value;
}

}  // namespace

RainColumn rain_column(int column) {
    std::uint32_t seed = mix(static_cast<std::uint32_t>(column) + 20251128u);
    RainColumn result;
    result.rows_per_second = kMinSpeed + kSpeedSpread * static_cast<float>(seed % 1000u) / 1000.0f;
    result.trail_length = kMinTrail + static_cast<int>((seed >> 10) % static_cast<std::uint32_t>(kTrailSpread));
    result.start_share = static_cast<float>((seed >> 16) % 1000u) / 1000.0f;
    return result;
}

float rain_head_position(const RainColumn& column, int rows, std::uint64_t time_ms) {
    // double on purpose: time_ms counts from the start of the computer, and a float cannot tell milliseconds apart
    // after a few hours (after 6 days it steps by 64 ms, which made the rain move in jumps).
    double cycle_length = static_cast<double>(rows + column.trail_length);
    double fallen = static_cast<double>(column.start_share) * cycle_length +
                    static_cast<double>(column.rows_per_second) * static_cast<double>(time_ms) / 1000.0;
    return static_cast<float>(std::fmod(fallen, cycle_length));
}

int rain_head_row(const RainColumn& column, int rows, std::uint64_t time_ms) {
    return static_cast<int>(rain_head_position(column, rows, time_ms));
}

float rain_stream_brightness(int cells_behind_head, int trail_length) {
    if (cells_behind_head < 0 || cells_behind_head >= trail_length) {
        return 0.0f;
    }
    return 1.0f - static_cast<float>(cells_behind_head) / static_cast<float>(trail_length);
}

float rain_brightness(int head_row, int row, int trail_length) {
    int distance = head_row - row;
    if (distance < 0 || distance >= trail_length) {
        return 0.0f;
    }
    return 1.0f - static_cast<float>(distance) / static_cast<float>(trail_length);
}

wchar_t rain_glyph(int column, int row, std::uint64_t time_ms) {
    std::uint32_t cell = mix(static_cast<std::uint32_t>(column) * 7919u + static_cast<std::uint32_t>(row) * 104729u);
    std::uint64_t step = (time_ms + cell % kGlyphChangeMs) / kGlyphChangeMs;
    std::uint32_t choice = mix(cell + static_cast<std::uint32_t>(step)) % (kKatakanaCount + kDigitCount);
    if (choice < static_cast<std::uint32_t>(kKatakanaCount)) {
        return static_cast<wchar_t>(kFirstKatakana + choice);
    }
    return static_cast<wchar_t>(L'0' + (choice - kKatakanaCount));
}

}  // namespace witty
