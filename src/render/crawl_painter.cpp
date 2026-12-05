// MODULE: render/crawl_painter
// RESPONSIBILITY: Implementation of the crawl painter.
// DEPENDS ON: render/crawl_painter.h, render/color_resolver.h, render/tab_bar_painter.h
// EXPOSES: see crawl_painter.h
#include "render/crawl_painter.h"

#include <d2d1effects_2.h>

#include "render/color_resolver.h"
#include "render/crawl_geometry.h"
#include "render/tab_bar_painter.h"

namespace witty {

namespace {

constexpr float kFadeShare = 0.1f;  // how much of the picture below the far edge fades out
constexpr float kStarRed = 0.85f;
constexpr float kStarGreen = 0.90f;
constexpr float kStarBlue = 1.0f;

D2D1_MATRIX_4X4_F to_d2d_matrix(const std::array<float, 16>& values) {
    D2D1_MATRIX_4X4_F matrix = {};
    for (int index = 0; index < 16; ++index) {
        matrix.m[index / 4][index % 4] = values[static_cast<size_t>(index)];
    }
    return matrix;
}

// Draws the tilted picture so that it fades out towards the far edge and the stars behind it shine through.
HRESULT draw_faded_picture(ID2D1DeviceContext* context, ID2D1Effect* picture, float height, float tilt) {
    float far_edge = crawl_far_edge_y(height, tilt);
    float fade_end = far_edge + (height - far_edge) * kFadeShare;
    D2D1_GRADIENT_STOP stops[2] = {{0.0f, D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f)},
                                   {1.0f, D2D1::ColorF(0.0f, 0.0f, 0.0f, 1.0f)}};
    Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> collection;
    HRESULT result = context->CreateGradientStopCollection(stops, 2, &collection);
    if (FAILED(result)) {
        return result;
    }
    Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> brush;
    result = context->CreateLinearGradientBrush(
        D2D1::LinearGradientBrushProperties(D2D1::Point2F(0.0f, far_edge), D2D1::Point2F(0.0f, fade_end)),
        collection.Get(), &brush);
    if (FAILED(result)) {
        return result;
    }
    context->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), nullptr, D2D1_ANTIALIAS_MODE_ALIASED,
                                              D2D1::IdentityMatrix(), 1.0f, brush.Get()),
                       nullptr);
    context->DrawImage(picture);
    context->PopLayer();
    return S_OK;
}

// The stars are the background of the whole window.
void draw_stars(const Painter& painter, float width, float height) {
    for (const Star& star : crawl_stars(width, height)) {
        painter.brush->SetColor(D2D1::ColorF(kStarRed, kStarGreen, kStarBlue, star.brightness));
        painter.context->FillRectangle(D2D1::RectF(star.x, star.y, star.x + star.size, star.y + star.size),
                                       painter.brush);
    }
}

// The typing line must stay in front: move the panes down until the cursor line of the focused pane
// (the first pane when none has focus) rests on the bottom edge. Older lines then run away upward.
SceneView with_cursor_in_front(const SceneView& scene, const DwriteFont& font, float window_height) {
    SceneView moved = scene;
    if (moved.panes.empty()) {
        return moved;
    }
    size_t lead = 0;
    for (size_t index = 0; index < moved.panes.size(); ++index) {
        if (moved.panes[index].focused) {
            lead = index;
            break;
        }
    }
    const PaneView& pane = moved.panes[lead];
    float cursor_bottom = pane.y + static_cast<float>(pane.frame.screen->cursor_row() + 1) * font.cell_height();
    float shift = window_height - cursor_bottom;
    if (shift <= 0.0f) {
        return moved;
    }
    for (PaneView& each : moved.panes) {
        each.y += shift;
    }
    return moved;
}

}  // namespace

void CrawlPainter::clear() {
    layer_.clear();
    perspective_.Reset();
}

HRESULT CrawlPainter::ensure_perspective(ID2D1DeviceContext* context) {
    if (perspective_ != nullptr) {
        return S_OK;
    }
    HRESULT result = context->CreateEffect(CLSID_D2D13DTransform, &perspective_);
    if (FAILED(result)) {
        return result;
    }
    perspective_->SetValue(D2D1_3DTRANSFORM_PROP_INTERPOLATION_MODE, D2D1_3DTRANSFORM_INTERPOLATION_MODE_ANISOTROPIC);
    return S_OK;
}

HRESULT CrawlPainter::paint(ID2D1DeviceContext* context, const DwriteFont& font, const SceneView& scene,
                            ImageBitmapCache& images) {
    D2D1_SIZE_U size = context->GetPixelSize();
    HRESULT result = layer_.ensure(context, size);
    if (SUCCEEDED(result)) {
        result = ensure_perspective(context);
    }
    if (FAILED(result)) {
        return result;
    }
    perspective_->SetInput(0, layer_.bitmap());
    D2D1_COLOR_F background = color_from_rgb(scene.theme.background);
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
    result = context->CreateSolidColorBrush(background, &brush);
    if (FAILED(result)) {
        return result;
    }
    Painter painter = {context, brush.Get(), &font};
    float width = static_cast<float>(size.width);
    float height = static_cast<float>(size.height);
    float tilt = kNormalCrawlTilt * static_cast<float>(scene.theme.effect_strength) / 100.0f;
    images.begin_frame();
    SceneView in_front = with_cursor_in_front(scene, font, context->GetSize().height);
    layer_.begin(context);
    paint_panes(painter, images, in_front);
    result = layer_.end(context);
    if (SUCCEEDED(result)) {
        perspective_->SetValue(D2D1_3DTRANSFORM_PROP_TRANSFORM_MATRIX, to_d2d_matrix(crawl_matrix(width, height, tilt)));
        context->BeginDraw();
        context->Clear(background);
        draw_stars(painter, width, height);
        HRESULT fade_result = draw_faded_picture(context, perspective_.Get(), height, tilt);
        if (scene.tab_bar_height > 0.0f) {
            paint_tab_bar(context, brush.Get(), font, scene);
        }
        HRESULT end_result = context->EndDraw();
        result = FAILED(end_result) ? end_result : fade_result;
    }
    images.end_frame();
    return result;
}

}  // namespace witty
