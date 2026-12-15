// MODULE: render/software_decoration_painter
// RESPONSIBILITY: Implementation of draw_row_decorations.
// DEPENDS ON: render/software_decoration_painter.h
// EXPOSES: see software_decoration_painter.h
#include "render/software_decoration_painter.h"

#include <cmath>

namespace witty {

namespace {

constexpr float kLineThickness = 1.0f;
constexpr float kBottomInset = 1.0f;       // gap between the lowest line and the cell bottom
constexpr float kDoubleLineGap = 2.0f;     // distance between the two lines of a double underline
constexpr float kDotStep = 3.0f;           // dotted: distance from one dot to the next
constexpr float kDashLength = 4.0f;        // dashed: length of a dash
constexpr float kDashStep = 6.0f;          // dashed: distance from one dash to the next
constexpr float kCurlyHalfPeriod = 3.0f;   // curly: pixels from a crest to the next trough

struct Line {
    float left;
    float right;
    float top;
};

void draw_solid(const RectFiller& canvas, const Line& line, const ColorF& color) {
    canvas(line.left, line.top, line.right, line.top + kLineThickness, color);
}

void draw_segments(const RectFiller& canvas, const Line& line, float length, float step, const ColorF& color) {
    for (float start = line.left; start < line.right; start += step) {
        float end = start + length < line.right ? start + length : line.right;
        canvas(start, line.top, end, line.top + kLineThickness, color);
    }
}

// A zigzag one pixel thick: one pixel column at a time, up for one half period and down for the next.
void draw_curly(const RectFiller& canvas, const Line& line, const ColorF& color) {
    int step = 0;
    for (float x = line.left; x < line.right; x += 1.0f, ++step) {
        bool crest = static_cast<int>(static_cast<float>(step) / kCurlyHalfPeriod) % 2 == 0;
        float top = crest ? line.top - kLineThickness : line.top + kLineThickness;
        canvas(x, top, x + 1.0f, top + kLineThickness, color);
    }
}

void draw_underline(const RectFiller& canvas, UnderlineStyle style, const Line& line, const ColorF& color) {
    switch (style) {
        case UnderlineStyle::None:
            return;
        case UnderlineStyle::Single:
            draw_solid(canvas, line, color);
            return;
        case UnderlineStyle::Double:
            draw_solid(canvas, line, color);
            draw_solid(canvas, Line{line.left, line.right, line.top - kDoubleLineGap}, color);
            return;
        case UnderlineStyle::Curly:
            draw_curly(canvas, line, color);
            return;
        case UnderlineStyle::Dotted:
            draw_segments(canvas, line, kLineThickness, kDotStep, color);
            return;
        case UnderlineStyle::Dashed:
            draw_segments(canvas, line, kDashLength, kDashStep, color);
            return;
    }
}

}  // namespace

void draw_row_decorations(PixelCanvas& canvas, const std::vector<ResolvedCell>& cells, float left, float row_top,
                          float cell_width, float cell_height) {
    RectFiller fill = [&canvas](float l, float t, float r, float b, const ColorF& color) { canvas.fill_rect(l, t, r, b, color); };
    emit_row_decorations(fill, cells, left, row_top, cell_width, cell_height);
}

void emit_row_decorations(const RectFiller& canvas, const std::vector<ResolvedCell>& cells, float left, float row_top,
                          float cell_width, float cell_height) {
    for (std::size_t column = 0; column < cells.size(); ++column) {
        const ResolvedCell& cell = cells[column];
        float cell_left = left + static_cast<float>(column) * cell_width;
        float cell_right = cell_left + cell_width;
        const ColorF& color = cell.colors.underline;
        float underline_top = row_top + cell_height - kBottomInset - kLineThickness;
        draw_underline(canvas, cell.underline, Line{cell_left, cell_right, underline_top}, color);
        if (cell.strikethrough) {
            draw_solid(canvas, Line{cell_left, cell_right, row_top + std::floor(cell_height / 2.0f)}, color);
        }
    }
}

}  // namespace witty
