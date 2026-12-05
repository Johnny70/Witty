// MODULE: render/frame_painter
// RESPONSIBILITY: Implementation of frame painting.
// DEPENDS ON: render/frame_painter.h, render/tab_bar_painter.h, text/text_encoding.h
// EXPOSES: see frame_painter.h
#include "render/frame_painter.h"

#include <wrl/client.h>

#include <string>
#include <vector>

#include "render/cell_resolver.h"
#include "render/color_resolver.h"
#include "render/cursor_painter.h"
#include "render/decoration_painter.h"
#include "render/image_painter.h"
#include "render/painter.h"
#include "render/tab_bar_painter.h"
#include "text/text_encoding.h"

namespace witty {

namespace {

struct TextRun {
    int start_column = 0;
    std::wstring text;
    D2D1_COLOR_F color = {};
    bool bold = false;
    bool italic = false;
};

void fill(const Painter& painter, const D2D1_RECT_F& area, const D2D1_COLOR_F& color) {
    painter.brush->SetColor(color);
    painter.context->FillRectangle(area, painter.brush);
}

void draw_backgrounds(const Painter& painter, const std::vector<ResolvedCell>& cells,
                      int row) {
    float width = painter.font->cell_width();
    float height = painter.font->cell_height();
    int count = static_cast<int>(cells.size());
    int column = 0;
    while (column < count) {
        const CellColors& colors = cells[static_cast<size_t>(column)].colors;
        if (colors.background_is_default) {
            ++column;
            continue;
        }
        int end = column + 1;
        while (end < count && !cells[static_cast<size_t>(end)].colors.background_is_default &&
               same_color(cells[static_cast<size_t>(end)].colors.background, colors.background)) {
            ++end;
        }
        fill(painter, D2D1::RectF(column * width, row * height, end * width, (row + 1) * height),
             colors.background);
        column = end;
    }
}

void draw_text(const Painter& painter, int row, int column, const std::wstring& text,
               const D2D1_COLOR_F& color, bool bold, bool italic) {
    if (text.empty()) {
        return;
    }
    float width = painter.font->cell_width();
    float height = painter.font->cell_height();
    float left = column * width;
    float top = row * height;
    painter.brush->SetColor(color);
    painter.context->DrawText(text.c_str(), static_cast<UINT32>(text.size()),
                              painter.font->format_for(bold, italic),
                              D2D1::RectF(left, top, left + (text.size() + 2) * width, top + height),
                              painter.brush, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
}

void flush_run(const Painter& painter, int row, TextRun& run) {
    while (!run.text.empty() && run.text.back() == L' ') {
        run.text.pop_back();
    }
    draw_text(painter, row, run.start_column, run.text, run.color, run.bold, run.italic);
    run.text.clear();
}

void draw_row_text(const Painter& painter, const std::vector<ResolvedCell>& cells, int row) {
    TextRun run;
    for (int column = 0; column < static_cast<int>(cells.size()); ++column) {
        const ResolvedCell& cell = cells[static_cast<size_t>(column)];
        if (cell.continuation) {
            flush_run(painter, row, run);
            continue;
        }
        bool is_ascii = cell.codepoint >= 0x20 && cell.codepoint <= 0x7E;
        bool has_marks = cell.combining[0] != 0;
        if (!is_ascii || has_marks) {
            flush_run(painter, row, run);
            std::wstring text = utf16_from_codepoint(cell.codepoint);
            for (char32_t mark : cell.combining) {
                if (mark != 0) {
                    text += utf16_from_codepoint(mark);
                }
            }
            draw_text(painter, row, column, text, cell.colors.foreground, cell.bold, cell.italic);
            continue;
        }
        bool continues_run = !run.text.empty() && same_color(run.color, cell.colors.foreground) &&
                             run.bold == cell.bold && run.italic == cell.italic;
        if (!continues_run) {
            flush_run(painter, row, run);
            if (cell.codepoint == U' ') {
                continue;
            }
            run.start_column = column;
            run.color = cell.colors.foreground;
            run.bold = cell.bold;
            run.italic = cell.italic;
        }
        run.text.push_back(static_cast<wchar_t>(cell.codepoint));
    }
    flush_run(painter, row, run);
}

void paint_pane(const Painter& painter, ImageBitmapCache& images, const PaneView& pane) {
    painter.context->SetTransform(D2D1::Matrix3x2F::Translation(pane.x, pane.y));
    painter.context->PushAxisAlignedClip(D2D1::RectF(0.0f, 0.0f, pane.width, pane.height),
                                         D2D1_ANTIALIAS_MODE_ALIASED);
    int rows = pane.frame.screen->rows();
    std::vector<std::vector<ResolvedCell>> resolved_rows;
    for (int row = 0; row < rows; ++row) {
        resolved_rows.push_back(resolve_row(pane.frame, row));
        draw_backgrounds(painter, resolved_rows.back(), row);
    }
    paint_images(painter, images, pane.placements, true);
    for (int row = 0; row < rows; ++row) {
        draw_row_text(painter, resolved_rows[static_cast<size_t>(row)], row);
        draw_decorations(painter, resolved_rows[static_cast<size_t>(row)], row);
    }
    paint_images(painter, images, pane.placements, false);
    paint_thin_cursor(painter, pane.frame);
    painter.context->PopAxisAlignedClip();
    painter.context->SetTransform(D2D1::Matrix3x2F::Identity());
}

void paint_focus_border(const Painter& painter, const PaneView& pane) {
    painter.brush->SetColor(D2D1::ColorF(0.30f, 0.55f, 0.85f));
    painter.context->DrawRectangle(
        D2D1::RectF(pane.x - 2.5f, pane.y - 2.5f, pane.x + pane.width + 2.5f,
                    pane.y + pane.height + 2.5f),
        painter.brush, 1.0f);
}

}  // namespace

void paint_panes(const Painter& painter, ImageBitmapCache& images, const SceneView& scene) {
    for (const PaneView& pane : scene.panes) {
        if (scene.theme.border_share > 0.0f) {
            // The window shows the border color; the screen inside the border has the theme background.
            painter.brush->SetColor(color_from_rgb(scene.theme.background));
            painter.context->FillRectangle(D2D1::RectF(pane.x, pane.y, pane.x + pane.width, pane.y + pane.height),
                                           painter.brush);
        }
        paint_pane(painter, images, pane);
        if (scene.mark_focused_pane && pane.focused) {
            paint_focus_border(painter, pane);
        }
    }
}

HRESULT paint_scene(ID2D1DeviceContext* context, const DwriteFont& font, const SceneView& scene,
                    ImageBitmapCache& images) {
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
    HRESULT result = context->CreateSolidColorBrush(color_from_rgb(scene.theme.background), &brush);
    if (FAILED(result)) {
        return result;
    }
    Painter painter = {context, brush.Get(), &font};
    images.begin_frame();
    context->BeginDraw();
    context->Clear(color_from_rgb(outer_color(scene.theme)));
    paint_panes(painter, images, scene);
    if (scene.tab_bar_height > 0.0f) {
        paint_tab_bar(context, brush.Get(), font, scene);
    }
    HRESULT end_result = context->EndDraw();
    images.end_frame();
    return end_result;
}

}  // namespace witty
