// MODULE: settings_ui/panel_theme_card
// RESPONSIBILITY: Implementation of the theme card painting.
// DEPENDS ON: settings_ui/panel_theme_card.h
// EXPOSES: see panel_theme_card.h
#include "settings_ui/panel_theme_card.h"

#include <cmath>

namespace witty {

namespace {

constexpr int kBrightGreen = 10;
constexpr int kYellow = 3;
constexpr int kBrightBlue = 12;
constexpr int kBrightRed = 9;
constexpr double kSubtitleMix = 0.45;

// Draws `text` and returns the x where the next piece starts.
int piece(PanelCanvas& canvas, const std::string& text, int x, int y, const Rgb& color) {
    canvas.text(x, y, text, color);
    return x + canvas.text_width(text);
}

void draw_sample(PanelCanvas& canvas, const Theme& theme, int x, int y) {
    int line = canvas.line_height();
    int next = piece(canvas, "$ ", x, y, theme.ansi[kBrightGreen]);
    piece(canvas, "git status", next, y, theme.foreground);
    next = piece(canvas, "modified: ", x, y + line, theme.ansi[kYellow]);
    piece(canvas, "main.cpp", next, y + line, theme.ansi[kBrightBlue]);
    next = piece(canvas, "error: ", x, y + 2 * line, theme.ansi[kBrightRed]);
    // Selection and cursor as Witty draws them: unset colors swap the cell colors.
    int width = canvas.text_width("select");
    canvas.fill(next, y + 2 * line, width, line, theme.selection_background.value_or(theme.foreground));
    canvas.text(next, y + 2 * line, "select", theme.selection_foreground.value_or(theme.background));
    canvas.fill(next + width + 2, y + 2 * line, canvas.char_width(), line, theme.cursor.value_or(theme.foreground));
}

void draw_swatches(PanelCanvas& canvas, const Theme& theme, const Rect& card, int pad) {
    int size = canvas.line_height() * 7 / 10 + 4;
    int gap = 2;
    int left = card.right() - pad - (8 * size + 7 * gap);
    int top = card.y + (card.height - (2 * size + gap)) / 2;
    for (int index = 0; index < 16; ++index) {
        canvas.fill(left + (index % 8) * (size + gap), top + (index / 8) * (size + gap), size, size,
                    theme.ansi[static_cast<size_t>(index)]);
    }
}

}  // namespace

Rgb mix_colors(const Rgb& first, const Rgb& second, double share) {
    auto mix = [share](std::uint8_t a, std::uint8_t b) {
        return static_cast<std::uint8_t>(std::lround(a + (b - a) * share));
    };
    return {mix(first.red, second.red), mix(first.green, second.green), mix(first.blue, second.blue)};
}

void draw_panel_theme_card(PanelCanvas& canvas, const Rect& slot, const CatalogTheme& entry, bool in_use,
                           const Rgb& accent, const PanelMetrics& metrics) {
    const Theme& theme = entry.theme;
    int inset = 3;
    Rect card = {slot.x + inset, slot.y + inset, slot.width - 2 * inset, slot.height - 2 * inset};
    canvas.fill(card.x, card.y, card.width, card.height, theme.background);
    canvas.frame(card.x, card.y, card.width, card.height, in_use ? accent : Rgb{128, 128, 128}, in_use ? 3 : 1);

    int pad = metrics.pad() + 4;
    int left = card.x + pad;
    int middle = card.y + card.height / 2;
    int line = canvas.line_height();
    int name_width = card.width / 4;
    canvas.text(left, middle - line, entry.name, theme.foreground, true, name_width);
    std::string subtitle = in_use ? (entry.is_custom ? "In use - your theme" : "In use") : (entry.is_custom ? "Your theme" : "");
    canvas.text(left, middle + 2, subtitle, mix_colors(theme.foreground, theme.background, kSubtitleMix), false, name_width);
    int sample_x = left + name_width + pad;
    int swatches_width = 8 * (line * 7 / 10 + 4) + 7 * 2;
    if (sample_x + canvas.char_width() * 28 + swatches_width + 2 * pad < card.right()) {
        draw_sample(canvas, theme, sample_x, card.y + (card.height - 3 * line) / 2);
    }
    draw_swatches(canvas, theme, card, pad);
}

}  // namespace witty
