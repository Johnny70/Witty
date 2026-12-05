// MODULE: render/cell_resolver
// RESPONSIBILITY: Turn one screen row into cells with final colors and text attributes to draw.
// DEPENDS ON: render/scene_view.h, render/color_resolver.h
// EXPOSES: ResolvedCell, UnderlineStyle use, resolve_row
#pragma once

#include <array>
#include <vector>

#include "render/color_resolver.h"
#include "render/scene_view.h"
#include "vt/cell.h"

namespace witty {

struct ResolvedCell {
    char32_t codepoint;  // U' ' for hidden text
    CellColors colors;
    bool bold;
    bool italic;
    bool strikethrough;
    UnderlineStyle underline;
    bool wide;                          // first half of a two-cell character
    bool continuation;                  // second half: draws nothing, the first half covers it
    std::array<char32_t, 2> combining;  // marks drawn on top of `codepoint`
};

// Applies selection and block cursor inversion, dim, hidden text and the history offset of `view`.
std::vector<ResolvedCell> resolve_row(const FrameView& view, int row);

}  // namespace witty
