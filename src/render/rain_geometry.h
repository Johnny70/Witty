// MODULE: render/rain_geometry
// RESPONSIBILITY: Pure, deterministic geometry of the Matrix rain: speed and trail of each column, where the head is, how bright a cell is, which glyph it shows.
// DEPENDS ON: nothing
// EXPOSES: RainColumn, rain_column, rain_head_row, rain_head_position, rain_stream_brightness, rain_brightness, rain_glyph
#pragma once

#include <cstdint>

namespace witty {

struct RainColumn {
    float rows_per_second = 0.0f;  // fall speed of the head
    int trail_length = 0;          // cells behind the head that still glow
    float start_share = 0.0f;      // 0..1, where in its cycle the column starts at time 0
};

// Same column number always gives the same column.
RainColumn rain_column(int column);

// Row of the head at `time_ms` for a screen of `rows` rows. The head runs from row 0 down
// until its whole trail has left the screen, then starts again at the top.
int rain_head_row(const RainColumn& column, int rows, std::uint64_t time_ms);

// The same as rain_head_row but with the part of a row already fallen: 12.5 = halfway from row 12 to row 13.
// The head, and every glyph behind it, is drawn at this position in pixels, so a stream moves smoothly.
// Always 0 <= position < rows + trail_length.
float rain_head_position(const RainColumn& column, int rows, std::uint64_t time_ms);

// Brightness of the glyph `cells_behind_head` places behind the head of a stream: 1 for the head (0), fading to just above 0
// at the end of the trail, 0 beyond it. The glyphs of a stream fall together, so this does not depend on the row.
float rain_stream_brightness(int cells_behind_head, int trail_length);

// 0 = nothing, 1 = the head cell, in between the fading trail above the head. `row` below the head gives 0.
float rain_brightness(int head_row, int row, int trail_length);

// A half-width katakana letter or a digit; changes slowly over time. Never 0.
wchar_t rain_glyph(int column, int row, std::uint64_t time_ms);

}  // namespace witty
