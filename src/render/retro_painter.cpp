// MODULE: render/retro_painter
// RESPONSIBILITY: Implementation of the retro painter.
// DEPENDS ON: render/retro_painter.h, render/retro_motion.h, render/color_resolver.h, render/tab_bar_painter.h
// EXPOSES: see retro_painter.h
#include "render/retro_painter.h"

#include <d2d1effects.h>

#include <algorithm>
#include <cmath>

#include "render/color_resolver.h"
#include "render/retro_motion.h"
#include "render/tab_bar_painter.h"

namespace witty {

namespace {

constexpr float kGlowSpread = 2.0f;       // blur radius in pixels
constexpr int kGlowPasses = 1;            // how strongly the blur is added
constexpr float kScanlineSpacing = 3.0f;  // one dark line every 3 pixels
constexpr float kScanlineAlpha = 0.2f;
constexpr float kCrtScanlineAlpha = 0.14f;  // the calm monitor look (Crt)
constexpr float kCrtVignetteAlpha = 0.4f;
constexpr float kVignetteStart = 0.55f;  // share of the radius that stays clear
constexpr float kVignetteAlpha = 0.65f;
constexpr float kBandHeightShare = 0.14f;
constexpr float kBandAlpha = 0.05f;

void draw_scanlines(const Painter& painter, float width, float height, float alpha) {
    painter.brush->SetColor(D2D1::ColorF(0.0f, 0.0f, 0.0f, alpha));
    for (float y = 1.0f; y < height; y += kScanlineSpacing) {
        painter.context->FillRectangle(D2D1::RectF(0.0f, y, width, y + 1.0f), painter.brush);
    }
}

HRESULT draw_vignette(ID2D1DeviceContext* context, float width, float height, float alpha) {
    D2D1_GRADIENT_STOP stops[3] = {{0.0f, D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f)},
                                   {kVignetteStart, D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f)},
                                   {1.0f, D2D1::ColorF(0.0f, 0.0f, 0.0f, alpha)}};
    Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> collection;
    HRESULT result = context->CreateGradientStopCollection(stops, 3, &collection);
    if (FAILED(result)) {
        return result;
    }
    float radius = std::hypot(width, height) / 2.0f;
    Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> brush;
    result = context->CreateRadialGradientBrush(
        D2D1::RadialGradientBrushProperties(D2D1::Point2F(width / 2.0f, height / 2.0f), D2D1::Point2F(0.0f, 0.0f),
                                            radius, radius),
        collection.Get(), &brush);
    if (FAILED(result)) {
        return result;
    }
    context->FillRectangle(D2D1::RectF(0.0f, 0.0f, width, height), brush.Get());
    return S_OK;
}

HRESULT draw_rolling_band(ID2D1DeviceContext* context, float width, float height, float position) {
    float band_height = height * kBandHeightShare;
    float top = position * (height + band_height) - band_height;
    D2D1_GRADIENT_STOP stops[3] = {{0.0f, D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.0f)},
                                   {0.5f, D2D1::ColorF(1.0f, 1.0f, 1.0f, kBandAlpha)},
                                   {1.0f, D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.0f)}};
    Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> collection;
    HRESULT result = context->CreateGradientStopCollection(stops, 3, &collection);
    if (FAILED(result)) {
        return result;
    }
    Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> brush;
    result = context->CreateLinearGradientBrush(
        D2D1::LinearGradientBrushProperties(D2D1::Point2F(0.0f, top), D2D1::Point2F(0.0f, top + band_height)),
        collection.Get(), &brush);
    if (FAILED(result)) {
        return result;
    }
    context->FillRectangle(D2D1::RectF(0.0f, top, width, top + band_height), brush.Get());
    return S_OK;
}

}  // namespace

void RetroPainter::clear() {
    layer_.clear();
    glow_.Reset();
}

HRESULT RetroPainter::ensure_glow(ID2D1DeviceContext* context) {
    if (glow_ != nullptr) {
        return S_OK;
    }
    HRESULT result = context->CreateEffect(CLSID_D2D1GaussianBlur, &glow_);
    if (FAILED(result)) {
        return result;
    }
    glow_->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, kGlowSpread);
    return S_OK;
}

HRESULT RetroPainter::paint(ID2D1DeviceContext* context, const DwriteFont& font, const SceneView& scene,
                            ImageBitmapCache& images) {
    HRESULT result = layer_.ensure(context, context->GetPixelSize());
    if (SUCCEEDED(result)) {
        result = ensure_glow(context);
    }
    if (FAILED(result)) {
        return result;
    }
    glow_->SetInput(0, layer_.bitmap());
    D2D1_COLOR_F background = color_from_rgb(scene.theme.background);
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
    result = context->CreateSolidColorBrush(background, &brush);
    if (FAILED(result)) {
        return result;
    }
    Painter painter = {context, brush.Get(), &font};
    bool calm = scene.theme.effect == ScreenEffect::Crt;
    RetroMotion motion = calm ? RetroMotion{} : retro_motion(scene.effect_time_ms);
    D2D1_SIZE_F size = context->GetSize();

    images.begin_frame();
    layer_.begin(context);
    paint_panes(painter, images, scene);
    if (scene.tab_bar_height > 0.0f) {
        paint_tab_bar(context, brush.Get(), font, scene);
    }
    result = layer_.end(context);
    if (SUCCEEDED(result)) {
        context->BeginDraw();
        context->Clear(color_from_rgb(outer_color(scene.theme)));
        context->SetTransform(D2D1::Matrix3x2F::Translation(motion.shift_x, motion.shift_y));
        for (int pass = 0; pass < kGlowPasses; ++pass) {
            context->DrawImage(glow_.Get(), D2D1_INTERPOLATION_MODE_LINEAR, D2D1_COMPOSITE_MODE_PLUS);
        }
        context->DrawImage(layer_.bitmap());
        context->SetTransform(D2D1::Matrix3x2F::Identity());
        float strength = static_cast<float>(scene.theme.effect_strength) / 100.0f;
        draw_scanlines(painter, size.width, size.height,
                       std::min(1.0f, (calm ? kCrtScanlineAlpha : kScanlineAlpha) * strength));
        HRESULT overlay_result = calm ? S_OK : draw_rolling_band(context, size.width, size.height, motion.band_position);
        if (SUCCEEDED(overlay_result)) {
            overlay_result = draw_vignette(context, size.width, size.height, std::min(1.0f, (calm ? kCrtVignetteAlpha : kVignetteAlpha) * strength));
        }
        brush->SetColor(D2D1::ColorF(0.0f, 0.0f, 0.0f, motion.flicker_alpha));
        context->FillRectangle(D2D1::RectF(0.0f, 0.0f, size.width, size.height), brush.Get());
        HRESULT end_result = context->EndDraw();
        result = FAILED(end_result) ? end_result : overlay_result;
    }
    images.end_frame();
    return result;
}

}  // namespace witty
