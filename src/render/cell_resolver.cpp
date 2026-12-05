// MODULE: render/cell_resolver
// RESPONSIBILITY: Implementation of row resolution.
// DEPENDS ON: render/cell_resolver.h, render/cursor_painter.h
// EXPOSES: see cell_resolver.h
#include "render/cell_resolver.h"

#include "render/color_resolver.h"
#include "render/cursor_visibility.h"

namespace witty {

namespace {

// The selection color pair of the theme; a missing foreground keeps the text color of the cell.
void apply_selection_colors(const Theme& theme, CellColors& colors) {
    colors.background = color_from_rgb(theme.selection_background.value());
    colors.background_is_default = false;
    if (theme.selection_foreground.has_value()) {
        colors.foreground = color_from_rgb(theme.selection_foreground.value());
    }
}

// A block cursor in the theme cursor color; the character takes the cell's own background.
void apply_cursor_color(const Theme& theme, CellColors& colors) {
    colors.foreground = colors.background;
    colors.background = color_from_rgb(theme.cursor.value());
    colors.background_is_default = false;
}

}  // namespace

std::vector<ResolvedCell> resolve_row(const FrameView& view, int row) {
    const Screen& screen = *view.screen;
    int line = screen.scrollback_lines() - view.view_offset + row;
    bool block_cursor = screen.modes().cursor_shape == CursorShape::Block;
    bool cursor_row = block_cursor && cursor_is_shown(view) && row == screen.cursor_row();
    std::vector<ResolvedCell> cells;
    for (int column = 0; column < screen.columns(); ++column) {
        Cell cell = screen.line_cell(line, column);
        bool invert = cell.style.inverse;
        bool selected = view.selection != nullptr && view.selection->contains(line, column);
        bool own_selection_colors = selected && screen.theme().selection_background.has_value();
        if (selected && !own_selection_colors) {
            invert = !invert;
        }
        bool on_cursor = column == screen.cursor_column() ||
                         (cell.continuation && column == screen.cursor_column() + 1);
        bool own_cursor_color = cursor_row && on_cursor && screen.theme().cursor.has_value();
        if (cursor_row && on_cursor && !own_cursor_color) {
            invert = !invert;
        }
        ResolvedCell resolved;
        resolved.codepoint = cell.style.hidden ? U' ' : cell.codepoint;
        resolved.colors = resolve_cell_colors(cell.style, invert, screen.theme());
        if (own_selection_colors) {
            apply_selection_colors(screen.theme(), resolved.colors);
        }
        if (own_cursor_color) {
            apply_cursor_color(screen.theme(), resolved.colors);
        }
        resolved.bold = cell.style.bold;
        resolved.italic = cell.style.italic;
        resolved.strikethrough = cell.style.strikethrough;
        resolved.underline = cell.style.underline;
        resolved.wide = cell.wide;
        resolved.continuation = cell.continuation;
        resolved.combining = cell.combining;
        if (cell.hyperlink != 0 && resolved.underline == UnderlineStyle::None) {
            resolved.underline = UnderlineStyle::Dotted;  // marks a clickable link
        }
        cells.push_back(resolved);
    }
    return cells;
}

}  // namespace witty
