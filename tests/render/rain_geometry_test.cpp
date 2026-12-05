// MODULE: tests/render/rain_geometry_test
// RESPONSIBILITY: Check that the Matrix rain geometry is deterministic, in range and keeps falling.
// DEPENDS ON: render/rain_geometry.h
// EXPOSES: main
#include <cstdint>

#include "check.h"
#include "render/rain_geometry.h"

namespace {

constexpr int kRows = 40;

int test_column_is_deterministic_and_in_range() {
    for (int column = 0; column < 300; ++column) {
        witty::RainColumn first = witty::rain_column(column);
        witty::RainColumn second = witty::rain_column(column);
        CHECK(first.rows_per_second == second.rows_per_second);
        CHECK(first.trail_length == second.trail_length);
        CHECK(first.rows_per_second >= 6.0f && first.rows_per_second <= 20.0f);
        CHECK(first.trail_length >= 6 && first.trail_length <= 25);
        CHECK(first.start_share >= 0.0f && first.start_share < 1.0f);
    }
    return 0;
}

int test_columns_differ() {
    bool differs = false;
    for (int column = 1; column < 20; ++column) {
        differs = differs || witty::rain_column(column).rows_per_second != witty::rain_column(0).rows_per_second;
    }
    CHECK(differs);
    return 0;
}

int test_head_stays_in_cycle_and_moves() {
    witty::RainColumn column = witty::rain_column(3);
    bool moved = false;
    int first = witty::rain_head_row(column, kRows, 0);
    for (std::uint64_t time = 0; time < 60000; time += 100) {
        int head = witty::rain_head_row(column, kRows, time);
        CHECK(head >= 0 && head < kRows + column.trail_length);
        moved = moved || head != first;
    }
    CHECK(moved);
    return 0;
}

int test_brightness_fades_behind_the_head() {
    CHECK(witty::rain_brightness(10, 10, 8) == 1.0f);
    CHECK(witty::rain_brightness(10, 9, 8) < 1.0f);
    CHECK(witty::rain_brightness(10, 9, 8) > witty::rain_brightness(10, 5, 8));
    CHECK(witty::rain_brightness(10, 11, 8) == 0.0f);  // below the head
    CHECK(witty::rain_brightness(10, 2, 8) == 0.0f);   // past the end of the trail
    return 0;
}

int test_glyph_is_stable_and_printable() {
    for (int column = 0; column < 50; ++column) {
        for (int row = 0; row < 50; ++row) {
            wchar_t glyph = witty::rain_glyph(column, row, 1000);
            CHECK(glyph == witty::rain_glyph(column, row, 1000));
            bool katakana = glyph >= 0xFF71 && glyph <= 0xFF9D;
            bool digit = glyph >= L'0' && glyph <= L'9';
            CHECK(katakana || digit);
        }
    }
    return 0;
}

}  // namespace

int main() {
    int failures = 0;
    failures += test_column_is_deterministic_and_in_range();
    failures += test_columns_differ();
    failures += test_head_stays_in_cycle_and_moves();
    failures += test_brightness_fades_behind_the_head();
    failures += test_glyph_is_stable_and_printable();
    return failures == 0 ? 0 : 1;
}
