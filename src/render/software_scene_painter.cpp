// MODULE: render/software_scene_painter
// RESPONSIBILITY: Implementation of paint_scene_software, including the tab bar.
// DEPENDS ON: render/software_scene_painter.h, render/software_pane_painter.h, layout/tab_bar_geometry.h,
//             theme/tab_bar_colors.h
// EXPOSES: see software_scene_painter.h
#include "render/software_scene_painter.h"

#include <cmath>
#include <string>

#include "layout/tab_bar_geometry.h"
#include "render/color_resolver.h"
#include "render/software_pane_painter.h"
#include "theme/tab_bar_colors.h"

namespace witty {

namespace {

constexpr float kTabInsetPixels = 4.0f;
constexpr float kTabGapPixels = 1.0f;
constexpr char32_t kCloseMark = U'×';

// The wstring holds UTF-16 code units on every platform; a surrogate pair is one character.
std::u32string codepoints_of(const std::wstring& text) {
    std::u32string result;
    for (std::size_t index = 0; index < text.size(); ++index) {
        char32_t unit = static_cast<char32_t>(text[index]) & 0xFFFF;
        bool high = unit >= 0xD800 && unit < 0xDC00;
        bool has_low = index + 1 < text.size() && ((static_cast<char32_t>(text[index + 1]) & 0xFFFF) >= 0xDC00) &&
                       ((static_cast<char32_t>(text[index + 1]) & 0xFFFF) < 0xE000);
        if (high && has_low) {
            char32_t low = static_cast<char32_t>(text[index + 1]) & 0xFFFF;
            result.push_back(0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00));
            ++index;
        } else {
            result.push_back(unit);
        }
    }
    return result;
}

// Draws `text` one cell per character from `left`, stopping at `right`.
void draw_label(PixelCanvas& canvas, GlyphSource& font, const std::u32string& text, float left, float right,
                const ColorF& color) {
    int baseline_y = static_cast<int>(std::lround(kTabInsetPixels)) + font.baseline();
    canvas.set_clip(static_cast<int>(std::lround(left)), 0, static_cast<int>(std::lround(right)), canvas.height());
    float x = left;
    for (char32_t character : text) {
        canvas.blend_glyph(static_cast<int>(std::lround(x)), baseline_y, font.glyph(character, false), color);
        x += font.cell_width();
    }
    canvas.clear_clip();
}

}  // namespace

void paint_tab_bar_software(PixelCanvas& canvas, GlyphSource& font, const SceneView& scene) {
    TabBarColors colors = tab_bar_colors(scene.theme);
    ColorF active_text = color_from_rgb(colors.active_text);
    ColorF inactive_text = color_from_rgb(colors.inactive_text);
    canvas.fill_rect(0.0f, 0.0f, scene.window_width, scene.tab_bar_height, color_from_rgb(colors.bar));
    if (!scene.bar_prompt.empty()) {
        draw_label(canvas, font, codepoints_of(scene.bar_prompt), kTabInsetPixels, scene.window_width, active_text);
        return;
    }
    float tab_width = tab_width_pixels(font.cell_width());
    for (std::size_t index = 0; index < scene.tab_labels.size(); ++index) {
        bool active = static_cast<int>(index) == scene.active_tab;
        float left = static_cast<float>(index) * tab_width;
        float right = left + tab_width - kTabGapPixels;
        canvas.fill_rect(left, 0.0f, right, scene.tab_bar_height,
                         color_from_rgb(active ? colors.active_tab : colors.inactive_tab));
        float close_left = left + tab_width - static_cast<float>(kTabCloseCells) * font.cell_width();
        const ColorF& text_color = active ? active_text : inactive_text;
        draw_label(canvas, font, codepoints_of(scene.tab_labels[index]), left + kTabInsetPixels, close_left, text_color);
        draw_label(canvas, font, std::u32string(1, kCloseMark), close_left, right, text_color);
    }
}

void paint_scene_software(PixelCanvas& canvas, GlyphSource& font, const SceneView& scene) {
    canvas.clear_clip();
    canvas.fill_rect(0.0f, 0.0f, static_cast<float>(canvas.width()), static_cast<float>(canvas.height()),
                     color_from_rgb(outer_color(scene.theme)));
    for (const PaneView& pane : scene.panes) {
        paint_pane_software(canvas, font, scene.theme, pane, scene.mark_focused_pane && pane.focused);
    }
    if (scene.tab_bar_height > 0.0f) {
        paint_tab_bar_software(canvas, font, scene);
    }
}

}  // namespace witty
