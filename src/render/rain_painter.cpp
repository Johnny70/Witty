// MODULE: render/rain_painter
// RESPONSIBILITY: Implementation of paint_rain.
// DEPENDS ON: render/rain_painter.h, render/rain_geometry.h
// EXPOSES: see rain_painter.h
#include "render/rain_painter.h"

#include <wrl/client.h>

#include <algorithm>
#include <cmath>

#include "render/rain_geometry.h"

namespace witty {

namespace {

constexpr float kDimAlpha = 0.85f;  // how much of the terminal behind the rain is hidden
constexpr float kHeadRed = 0.80f;
constexpr float kHeadGreen = 1.0f;
constexpr float kHeadBlue = 0.84f;
constexpr float kTrailGreen = 1.0f;
constexpr float kTrailBlue = 0.27f;

D2D1_COLOR_F glyph_color(float brightness, bool is_head) {
    if (is_head) {
        return D2D1::ColorF(kHeadRed, kHeadGreen, kHeadBlue, 1.0f);
    }
    return D2D1::ColorF(0.0f, kTrailGreen, kTrailBlue, brightness * brightness);
}

void draw_column(ID2D1DeviceContext* context, ID2D1SolidColorBrush* brush, const DwriteFont& font, int column,
                 int rows, std::uint64_t time_ms) {
    RainColumn shape = rain_column(column);
    int head = rain_head_row(shape, rows, time_ms);
    float cell_width = font.cell_width();
    float cell_height = font.cell_height();
    int first_row = std::max(head - shape.trail_length + 1, 0);
    int last_row = std::min(head, rows - 1);
    for (int row = first_row; row <= last_row; ++row) {
        float brightness = rain_brightness(head, row, shape.trail_length);
        wchar_t glyph = rain_glyph(column, row, time_ms);
        float left = column * cell_width;
        float top = row * cell_height;
        brush->SetColor(glyph_color(brightness, row == head));
        context->DrawText(&glyph, 1, font.bold(), D2D1::RectF(left, top, left + 2.0f * cell_width, top + cell_height),
                          brush, D2D1_DRAW_TEXT_OPTIONS_NONE);
    }
}

}  // namespace

HRESULT paint_rain(ID2D1DeviceContext* context, const DwriteFont& font, std::uint64_t time_ms) {
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
    HRESULT result = context->CreateSolidColorBrush(D2D1::ColorF(0.0f, 0.0f, 0.0f, kDimAlpha), &brush);
    if (FAILED(result)) {
        return result;
    }
    D2D1_SIZE_F size = context->GetSize();
    int columns = static_cast<int>(std::ceil(size.width / font.cell_width()));
    int rows = static_cast<int>(std::ceil(size.height / font.cell_height()));
    context->BeginDraw();
    context->FillRectangle(D2D1::RectF(0.0f, 0.0f, size.width, size.height), brush.Get());
    for (int column = 0; column < columns; ++column) {
        draw_column(context, brush.Get(), font, column, rows, time_ms);
    }
    return context->EndDraw();
}

}  // namespace witty
