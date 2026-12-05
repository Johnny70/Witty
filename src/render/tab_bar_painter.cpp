// MODULE: render/tab_bar_painter
// RESPONSIBILITY: Implementation of paint_tab_bar.
// DEPENDS ON: render/tab_bar_painter.h, theme/tab_bar_colors.h
// EXPOSES: see tab_bar_painter.h
#include "render/tab_bar_painter.h"

#include "layout/tab_bar_geometry.h"
#include "render/color_resolver.h"
#include "theme/tab_bar_colors.h"

namespace witty {

namespace {

constexpr float kTabInsetPixels = 4.0f;
constexpr float kTabGapPixels = 1.0f;

void fill(ID2D1DeviceContext* context, ID2D1SolidColorBrush* brush, const D2D1_RECT_F& area,
          const D2D1_COLOR_F& color) {
    brush->SetColor(color);
    context->FillRectangle(area, brush);
}

}  // namespace

void paint_tab_bar(ID2D1DeviceContext* context, ID2D1SolidColorBrush* brush,
                   const DwriteFont& font, const SceneView& scene) {
    const TabBarColors colors = tab_bar_colors(scene.theme);
    const D2D1_COLOR_F bar_color = color_from_rgb(colors.bar);
    const D2D1_COLOR_F inactive_color = color_from_rgb(colors.inactive_tab);
    const D2D1_COLOR_F active_text_color = color_from_rgb(colors.active_text);
    const D2D1_COLOR_F inactive_text_color = color_from_rgb(colors.inactive_text);

    fill(context, brush, D2D1::RectF(0.0f, 0.0f, scene.window_width, scene.tab_bar_height),
         bar_color);
    if (!scene.bar_prompt.empty()) {
        brush->SetColor(active_text_color);
        context->DrawText(scene.bar_prompt.c_str(), static_cast<UINT32>(scene.bar_prompt.size()),
                          font.regular(),
                          D2D1::RectF(kTabInsetPixels, kTabInsetPixels, scene.window_width,
                                      scene.tab_bar_height),
                          brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        return;
    }
    float tab_width = tab_width_pixels(font.cell_width());
    for (size_t index = 0; index < scene.tab_labels.size(); ++index) {
        bool active = static_cast<int>(index) == scene.active_tab;
        float left = static_cast<float>(index) * tab_width;
        D2D1_RECT_F area = D2D1::RectF(left, 0.0f, left + tab_width - kTabGapPixels,
                                       scene.tab_bar_height);
        fill(context, brush, area, active ? color_from_rgb(colors.active_tab) : inactive_color);
        brush->SetColor(active ? active_text_color : inactive_text_color);
        const std::wstring& label = scene.tab_labels[index];
        float close_left = left + tab_width - static_cast<float>(kTabCloseCells) * font.cell_width();
        context->DrawText(label.c_str(), static_cast<UINT32>(label.size()), font.regular(),
                          D2D1::RectF(left + kTabInsetPixels, kTabInsetPixels,
                                      close_left, scene.tab_bar_height),
                          brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        context->DrawText(L"×", 1, font.regular(),
                          D2D1::RectF(close_left, kTabInsetPixels, left + tab_width - kTabGapPixels,
                                      scene.tab_bar_height),
                          brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
}

}  // namespace witty
