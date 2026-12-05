// MODULE: render/rain_painter
// RESPONSIBILITY: Implementation of RainPainter.
// DEPENDS ON: render/rain_painter.h, render/rain_geometry.h, log/log.h
// EXPOSES: see rain_painter.h
#include "render/rain_painter.h"

#include <wrl/client.h>

#include <algorithm>
#include <cmath>

#include "log/log.h"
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

}  // namespace

IDWriteTextLayout* RainPainter::layout_for(const DwriteFont& font, wchar_t glyph) {
    auto found = layouts_.find(glyph);
    if (found != layouts_.end()) {
        return found->second.Get();
    }
    Microsoft::WRL::ComPtr<IDWriteTextLayout> layout;
    HRESULT result = font.create_layout(std::wstring(1, glyph), true, 2.0f * font.cell_width(), font.cell_height(), layout);
    if (FAILED(result)) {
        log_error("rain_painter", "cannot make a text layout for glyph U+" + std::to_string(static_cast<unsigned>(glyph)) +
                                      ", hresult " + std::to_string(static_cast<long>(result)));
    }
    layouts_[glyph] = layout;  // a failure is remembered too, so it is logged once and the glyph is skipped
    return layout.Get();
}

void RainPainter::clear() { layouts_.clear(); }

HRESULT RainPainter::paint(ID2D1DeviceContext* context, const DwriteFont& font, std::uint64_t time_ms) {
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
    HRESULT result = context->CreateSolidColorBrush(D2D1::ColorF(0.0f, 0.0f, 0.0f, kDimAlpha), &brush);
    if (FAILED(result)) {
        return result;
    }
    D2D1_SIZE_F size = context->GetSize();
    float cell_width = font.cell_width();
    float cell_height = font.cell_height();
    int columns = static_cast<int>(std::ceil(size.width / cell_width));
    int rows = static_cast<int>(std::ceil(size.height / cell_height));
    context->BeginDraw();
    context->FillRectangle(D2D1::RectF(0.0f, 0.0f, size.width, size.height), brush.Get());
    for (int column = 0; column < columns; ++column) {
        RainColumn shape = rain_column(column);
        float head_position = rain_head_position(shape, rows, time_ms);
        // The whole stream falls as one: the glyph k places behind the head is k cells above it, in pixels, not in rows.
        for (int cells_behind_head = 0; cells_behind_head < shape.trail_length; ++cells_behind_head) {
            float top = (head_position - static_cast<float>(cells_behind_head)) * cell_height;
            if (top <= -cell_height) {
                break;  // this glyph and all further up are above the window
            }
            if (top >= size.height) {
                continue;
            }
            IDWriteTextLayout* layout = layout_for(font, rain_glyph(column, cells_behind_head, time_ms));
            if (layout == nullptr) {
                continue;
            }
            float brightness = rain_stream_brightness(cells_behind_head, shape.trail_length);
            brush->SetColor(glyph_color(brightness, cells_behind_head == 0));
            context->DrawTextLayout(D2D1::Point2F(column * cell_width, top), layout, brush.Get(),
                                    D2D1_DRAW_TEXT_OPTIONS_NONE);
        }
    }
    return context->EndDraw();
}

}  // namespace witty
