// MODULE: render/decoration_painter
// RESPONSIBILITY: Implementation of underline and strikethrough drawing.
// DEPENDS ON: render/decoration_painter.h
// EXPOSES: see decoration_painter.h
#include "render/decoration_painter.h"

#include <cmath>

namespace witty {

namespace {

constexpr float kLineThickness = 1.0f;       // pixels
constexpr float kBottomInset = 0.5f;         // gap between the lowest line and the cell bottom
constexpr float kDoubleLineGap = 2.0f;       // distance between the two lines of a double underline
constexpr float kDotStep = 3.0f;             // dotted: distance from one dot to the next
constexpr float kDashLength = 4.0f;          // dashed: length of a dash
constexpr float kDashStep = 6.0f;            // dashed: distance from one dash to the next
constexpr float kCurlyHalfPeriod = 3.0f;     // curly: pixels from a crest to the next trough
constexpr float kCurlyAmplitude = 1.5f;      // curly: how far the wave leaves its center line

struct Line {
    float left;
    float right;
    float top;  // top edge of a kLineThickness high line
};

void fill(const Painter& painter, const D2D1_RECT_F& area, const D2D1_COLOR_F& color) {
    painter.brush->SetColor(color);
    painter.context->FillRectangle(area, painter.brush);
}

void draw_solid(const Painter& painter, const Line& line, const D2D1_COLOR_F& color) {
    fill(painter, D2D1::RectF(line.left, line.top, line.right, line.top + kLineThickness), color);
}

void draw_segments(const Painter& painter, const Line& line, float length, float step,
                   const D2D1_COLOR_F& color) {
    for (float start = line.left; start < line.right; start += step) {
        float end = start + length < line.right ? start + length : line.right;
        fill(painter, D2D1::RectF(start, line.top, end, line.top + kLineThickness), color);
    }
}

// A triangle wave sampled one pixel column at a time.
void draw_curly(const Painter& painter, const Line& line, const D2D1_COLOR_F& color) {
    for (float x = line.left; x < line.right; x += 1.0f) {
        float phase = std::fmod(x - line.left, 2.0f * kCurlyHalfPeriod) / kCurlyHalfPeriod;
        float wave = phase < 1.0f ? phase : 2.0f - phase;  // 0..1..0
        float top = line.top - kCurlyAmplitude + 2.0f * kCurlyAmplitude * wave;
        fill(painter, D2D1::RectF(x, top, x + 1.0f, top + kLineThickness), color);
    }
}

void draw_underline(const Painter& painter, UnderlineStyle style, const Line& base,
                    const D2D1_COLOR_F& color) {
    switch (style) {
        case UnderlineStyle::Single: draw_solid(painter, base, color); break;
        case UnderlineStyle::Double: {
            draw_solid(painter, base, color);
            draw_solid(painter, {base.left, base.right, base.top - kDoubleLineGap - kLineThickness},
                       color);
            break;
        }
        case UnderlineStyle::Dotted: draw_segments(painter, base, kLineThickness, kDotStep, color); break;
        case UnderlineStyle::Dashed: draw_segments(painter, base, kDashLength, kDashStep, color); break;
        case UnderlineStyle::Curly:
            draw_curly(painter, {base.left, base.right, base.top - kCurlyAmplitude}, color);
            break;
        case UnderlineStyle::None: break;
    }
}

}  // namespace

void draw_decorations(const Painter& painter, const std::vector<ResolvedCell>& cells, int row) {
    float width = painter.font->cell_width();
    float height = painter.font->cell_height();
    float row_top = row * height;
    for (size_t index = 0; index < cells.size(); ++index) {
        const ResolvedCell& cell = cells[index];
        float left = static_cast<float>(index) * width;
        float right = left + width;
        float underline_top = row_top + height - kBottomInset - kLineThickness;
        draw_underline(painter, cell.underline, {left, right, underline_top}, cell.colors.underline);
        if (cell.strikethrough) {
            float middle = row_top + height * 0.5f;
            draw_solid(painter, {left, right, middle}, cell.colors.foreground);
        }
    }
}

}  // namespace witty
