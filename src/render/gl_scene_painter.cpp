// MODULE: render/gl_scene_painter
// RESPONSIBILITY: Implementation of emit_scene_gl and emit_tab_bar_gl; the same picture as the software painters, as quads.
// DEPENDS ON: render/gl_scene_painter.h, render/cell_resolver.h, render/color_resolver.h, render/cursor_visibility.h,
//             render/software_decoration_painter.h, render/tab_label_text.h, layout/tab_bar_geometry.h, theme/tab_bar_colors.h
// EXPOSES: see gl_scene_painter.h
#include "render/gl_scene_painter.h"

#include <cmath>
#include <vector>

#include "layout/tab_bar_geometry.h"
#include "render/cell_resolver.h"
#include "render/color_resolver.h"
#include "render/cursor_visibility.h"
#include "render/software_decoration_painter.h"
#include "render/tab_label_text.h"
#include "theme/tab_bar_colors.h"

namespace witty {

namespace {

constexpr float kThinCursorThickness = 2.0f;
constexpr float kFocusBorderOffset = 2.0f;
constexpr ColorF kFocusBorderColor = {0.30f, 0.55f, 0.85f, 1.0f};

// Everything a pane needs while it is turned into quads.
struct PaneContext {
    GlBatch& batch;
    GlyphAtlas& atlas;
    GlImageCache& images;
    GlyphSource& font;
    bool atlas_full = false;
};

void emit_glyph(PaneContext& context, float origin_x, float origin_y, char32_t codepoint, bool bold, const ColorF& color) {
    const AtlasGlyph* glyph = context.atlas.glyph(context.font, codepoint, bold);
    if (glyph == nullptr) {
        context.atlas_full = true;
        return;
    }
    context.batch.glyph(origin_x, origin_y, *glyph, color);
}

void emit_images(PaneContext& context, const PaneView& pane, bool below_text) {
    float cell_width = context.font.cell_width();
    float cell_height = context.font.cell_height();
    for (const VisiblePlacement& placement : pane.placements) {
        if ((placement.z_index < 0) != below_text || placement.image == nullptr || placement.display_width <= 0 ||
            placement.display_height <= 0 || placement.source_width <= 0 || placement.source_height <= 0) {
            continue;
        }
        GLuint texture = context.images.texture_for(placement.image);
        if (texture == 0) {
            continue;
        }
        float left = std::round(pane.x + static_cast<float>(placement.column) * cell_width) + static_cast<float>(placement.offset_x);
        float top = std::round(pane.y + static_cast<float>(placement.row) * cell_height) + static_cast<float>(placement.offset_y);
        float image_width = static_cast<float>(placement.image->width);
        float image_height = static_cast<float>(placement.image->height);
        context.batch.image(texture, left, top, left + static_cast<float>(placement.display_width),
                            top + static_cast<float>(placement.display_height),
                            static_cast<float>(placement.source_x) / image_width,
                            static_cast<float>(placement.source_y) / image_height,
                            static_cast<float>(placement.source_x + placement.source_width) / image_width,
                            static_cast<float>(placement.source_y + placement.source_height) / image_height);
    }
}

void emit_row(PaneContext& context, const PaneView& pane, int row) {
    std::vector<ResolvedCell> cells = resolve_row(pane.frame, row);
    float cell_width = context.font.cell_width();
    float cell_height = context.font.cell_height();
    float row_top = pane.y + static_cast<float>(row) * cell_height;
    for (std::size_t column = 0; column < cells.size(); ++column) {
        if (cells[column].colors.background_is_default) {
            continue;
        }
        float left = pane.x + static_cast<float>(column) * cell_width;
        context.batch.fill_rect(left, row_top, left + cell_width, row_top + cell_height, cells[column].colors.background);
    }
    float baseline_y = std::round(row_top) + static_cast<float>(context.font.baseline());
    for (std::size_t column = 0; column < cells.size(); ++column) {
        const ResolvedCell& cell = cells[column];
        if (cell.continuation || cell.codepoint == U' ') {
            continue;
        }
        float origin_x = std::round(pane.x + static_cast<float>(column) * cell_width);
        emit_glyph(context, origin_x, baseline_y, cell.codepoint, cell.bold, cell.colors.foreground);
        for (char32_t mark : cell.combining) {
            if (mark != 0) {
                emit_glyph(context, origin_x, baseline_y, mark, cell.bold, cell.colors.foreground);
            }
        }
    }
    RectFiller fill = [&context](float left, float top, float right, float bottom, const ColorF& color) {
        context.batch.fill_rect(left, top, right, bottom, color);
    };
    emit_row_decorations(fill, cells, pane.x, row_top, cell_width, cell_height);
}

void emit_thin_cursor(GlBatch& batch, const GlyphSource& font, const Theme& theme, const PaneView& pane) {
    const Screen& screen = *pane.frame.screen;
    CursorShape shape = screen.modes().cursor_shape;
    if (shape == CursorShape::Block || !cursor_is_shown(pane.frame)) {
        return;
    }
    ColorF color = color_from_rgb(theme.cursor.has_value() ? theme.cursor.value() : theme.foreground);
    float width = font.cell_width();
    float height = font.cell_height();
    float left = pane.x + static_cast<float>(screen.cursor_column()) * width;
    float top = pane.y + static_cast<float>(screen.cursor_row()) * height;
    if (shape == CursorShape::Bar) {
        batch.fill_rect(left, top, left + kThinCursorThickness, top + height, color);
    } else {
        batch.fill_rect(left, top + height - kThinCursorThickness, left + width, top + height, color);
    }
}

void emit_focus_border(GlBatch& batch, const PaneView& pane) {
    float left = pane.x - kFocusBorderOffset;
    float top = pane.y - kFocusBorderOffset;
    float right = pane.x + pane.width + kFocusBorderOffset;
    float bottom = pane.y + pane.height + kFocusBorderOffset;
    batch.fill_rect(left, top, right, top + 1.0f, kFocusBorderColor);
    batch.fill_rect(left, bottom - 1.0f, right, bottom, kFocusBorderColor);
    batch.fill_rect(left, top, left + 1.0f, bottom, kFocusBorderColor);
    batch.fill_rect(right - 1.0f, top, right, bottom, kFocusBorderColor);
}

void emit_pane(PaneContext& context, const Theme& theme, const PaneView& pane, bool mark_focus) {
    GlBatch& batch = context.batch;
    if (theme.border_share > 0.0f) {
        // The window shows the border color; the screen inside the border has the theme background.
        batch.fill_rect(pane.x, pane.y, pane.x + pane.width, pane.y + pane.height, color_from_rgb(theme.background));
    }
    batch.set_clip(static_cast<int>(std::lround(pane.x)), static_cast<int>(std::lround(pane.y)),
                   static_cast<int>(std::lround(pane.x + pane.width)), static_cast<int>(std::lround(pane.y + pane.height)));
    emit_images(context, pane, true);
    for (int row = 0; row < pane.frame.screen->rows(); ++row) {
        emit_row(context, pane, row);
    }
    emit_images(context, pane, false);
    emit_thin_cursor(batch, context.font, theme, pane);
    batch.clear_clip();
    if (mark_focus) {
        emit_focus_border(batch, pane);
    }
}

// One label, one cell per character from `left`, cut off at `right`.
bool emit_label(GlBatch& batch, GlyphAtlas& atlas, GlyphSource& font, const std::u32string& text, float left, float right,
                const ColorF& color) {
    float baseline_y = std::round(kTabInsetPixels) + static_cast<float>(font.baseline());
    batch.set_clip(static_cast<int>(std::lround(left)), 0, static_cast<int>(std::lround(right)), 1 << 20);
    bool ok = true;
    float x = left;
    for (char32_t character : text) {
        const AtlasGlyph* glyph = atlas.glyph(font, character, false);
        if (glyph == nullptr) {
            ok = false;
            break;
        }
        batch.glyph(std::round(x), baseline_y, *glyph, color);
        x += font.cell_width();
    }
    batch.clear_clip();
    return ok;
}

}  // namespace

bool emit_tab_bar_gl(GlBatch& batch, GlyphAtlas& atlas, GlyphSource& font, const SceneView& scene) {
    if (scene.tab_bar_height <= 0.0f) {
        return true;
    }
    TabBarColors colors = tab_bar_colors(scene.theme);
    ColorF active_text = color_from_rgb(colors.active_text);
    ColorF inactive_text = color_from_rgb(colors.inactive_text);
    batch.fill_rect(0.0f, 0.0f, scene.window_width, scene.tab_bar_height, color_from_rgb(colors.bar));
    if (!scene.bar_prompt.empty()) {
        return emit_label(batch, atlas, font, codepoints_of(scene.bar_prompt), kTabInsetPixels, scene.window_width, active_text);
    }
    bool ok = true;
    float tab_width = tab_width_pixels(font.cell_width());
    for (std::size_t index = 0; index < scene.tab_labels.size(); ++index) {
        bool active = static_cast<int>(index) == scene.active_tab;
        float left = static_cast<float>(index) * tab_width;
        float right = left + tab_width - kTabGapPixels;
        batch.fill_rect(left, 0.0f, right, scene.tab_bar_height, color_from_rgb(active ? colors.active_tab : colors.inactive_tab));
        float close_left = left + tab_width - static_cast<float>(kTabCloseCells) * font.cell_width();
        const ColorF& text_color = active ? active_text : inactive_text;
        ok = emit_label(batch, atlas, font, codepoints_of(scene.tab_labels[index]), left + kTabInsetPixels, close_left, text_color) && ok;
        ok = emit_label(batch, atlas, font, std::u32string(1, kCloseMark), close_left, right, text_color) && ok;
    }
    return ok;
}

bool emit_scene_gl(GlBatch& batch, GlyphAtlas& atlas, GlImageCache& images, GlyphSource& font, float width, float height,
                   const SceneView& scene) {
    batch.clear();
    batch.fill_rect(0.0f, 0.0f, width, height, color_from_rgb(outer_color(scene.theme)));
    PaneContext context = {batch, atlas, images, font};
    for (const PaneView& pane : scene.panes) {
        emit_pane(context, scene.theme, pane, scene.mark_focused_pane && pane.focused);
    }
    bool tab_bar_ok = emit_tab_bar_gl(batch, atlas, font, scene);
    return !context.atlas_full && tab_bar_ok;
}

}  // namespace witty
