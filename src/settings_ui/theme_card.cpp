// MODULE: settings_ui/theme_card
// RESPONSIBILITY: Implementation of the theme card painting.
// DEPENDS ON: settings_ui/theme_card.h, text/text_encoding.h
// EXPOSES: see theme_card.h
#include "settings_ui/theme_card.h"

#include <cmath>

#include "text/text_encoding.h"

namespace witty {

namespace {

constexpr int kCardInset = 4;
constexpr int kCardPadding = 14;
constexpr int kNameColumnWidth = 160;
constexpr int kSampleFontHeight = 14;
constexpr int kSampleLineHeight = 18;
constexpr int kSwatchSize = 15;
constexpr int kSwatchGap = 2;
constexpr int kFrameThickness = 3;
constexpr double kSubtitleMix = 0.45;
constexpr int kBrightGreen = 10;
constexpr int kYellow = 3;
constexpr int kBrightBlue = 12;
constexpr int kBrightRed = 9;

struct Painter {
    HDC context;
    int dpi;

    int px(int value) const { return MulDiv(value, dpi, 96); }
    void text(const std::string& text, int x, int y, const Rgb& color) const {
        std::wstring wide = utf16_from_utf8(text);
        SetTextColor(context, RGB(color.red, color.green, color.blue));
        TextOutW(context, x, y, wide.c_str(), static_cast<int>(wide.size()));
    }
    int text_width(const std::string& text) const {
        std::wstring wide = utf16_from_utf8(text);
        SIZE size = {};
        GetTextExtentPoint32W(context, wide.c_str(), static_cast<int>(wide.size()), &size);
        return size.cx;
    }
    void fill(const RECT& rect, const Rgb& color) const {
        HBRUSH brush = CreateSolidBrush(RGB(color.red, color.green, color.blue));
        FillRect(context, &rect, brush);
        DeleteObject(brush);
    }
};

// Draws `text` at (x, y) and returns the x where the next piece starts.
int piece(const Painter& painter, const std::string& text, int x, int y, const Rgb& color) {
    painter.text(text, x, y, color);
    return x + painter.text_width(text);
}

void draw_sample(const Painter& painter, const Theme& theme, int x, int y) {
    int line = painter.px(kSampleLineHeight);
    int next = piece(painter, "$ ", x, y, theme.ansi[kBrightGreen]);
    piece(painter, "git status", next, y, theme.foreground);
    next = piece(painter, "modified: ", x, y + line, theme.ansi[kYellow]);
    piece(painter, "main.cpp", next, y + line, theme.ansi[kBrightBlue]);
    next = piece(painter, "error: ", x, y + 2 * line, theme.ansi[kBrightRed]);
    int selection_x = next;
    // Selection and cursor as Witty draws them: unset colors swap the cell colors.
    Rgb selection_fill = theme.selection_background.value_or(theme.foreground);
    Rgb selection_text = theme.selection_foreground.value_or(theme.background);
    int selection_width = painter.text_width("select");
    painter.fill({selection_x, y + 2 * line, selection_x + selection_width, y + 3 * line}, selection_fill);
    painter.text("select", selection_x, y + 2 * line, selection_text);
    int cursor_x = selection_x + selection_width + painter.px(kSwatchGap);
    painter.fill({cursor_x, y + 2 * line, cursor_x + painter.px(8), y + 3 * line}, theme.cursor.value_or(theme.foreground));
}

void draw_swatches(const Painter& painter, const Theme& theme, const RECT& card) {
    int size = painter.px(kSwatchSize);
    int gap = painter.px(kSwatchGap);
    int width = 8 * size + 7 * gap;
    int left = card.right - painter.px(kCardPadding) - width;
    int top = card.top + (card.bottom - card.top - (2 * size + gap)) / 2;
    for (int index = 0; index < 16; ++index) {
        int column = index % 8;
        int row = index / 8;
        int x = left + column * (size + gap);
        int y = top + row * (size + gap);
        painter.fill({x, y, x + size, y + size}, theme.ansi[static_cast<size_t>(index)]);
    }
}

void draw_frame(const Painter& painter, const RECT& card, bool in_use) {
    RECT frame = card;
    int thickness = in_use ? painter.px(kFrameThickness) : 1;
    HBRUSH brush = GetSysColorBrush(in_use ? COLOR_HIGHLIGHT : COLOR_BTNSHADOW);
    for (int step = 0; step < thickness; ++step) {
        FrameRect(painter.context, &frame, brush);
        InflateRect(&frame, -1, -1);
    }
}

}  // namespace

Rgb blend_colors(const Rgb& first, const Rgb& second, double share) {
    auto mix = [share](std::uint8_t a, std::uint8_t b) {
        return static_cast<std::uint8_t>(std::lround(a + (b - a) * share));
    };
    return {mix(first.red, second.red), mix(first.green, second.green), mix(first.blue, second.blue)};
}

void draw_theme_card(const SettingsState& state, const DRAWITEMSTRUCT& item) {
    if (item.itemID == static_cast<UINT>(-1) || item.itemID >= state.catalog.size()) {
        return;
    }
    const CatalogTheme& entry = state.catalog[item.itemID];
    const Theme& theme = entry.theme;
    Painter painter = {item.hDC, state.dpi};
    bool in_use = (item.itemState & ODS_SELECTED) != 0;

    FillRect(item.hDC, &item.rcItem, GetSysColorBrush(COLOR_WINDOW));
    RECT card = item.rcItem;
    InflateRect(&card, -painter.px(kCardInset), -painter.px(kCardInset));
    painter.fill(card, theme.background);
    draw_frame(painter, card, in_use);

    SetBkMode(item.hDC, TRANSPARENT);
    int left = card.left + painter.px(kCardPadding);
    int middle = card.top + (card.bottom - card.top) / 2;
    HFONT old_font = static_cast<HFONT>(SelectObject(item.hDC, state.font));
    painter.text(entry.name, left, middle - painter.px(16), theme.foreground);
    std::string subtitle = in_use ? (entry.is_custom ? "In use - your theme" : "In use") : (entry.is_custom ? "Your theme" : "");
    painter.text(subtitle, left, middle + painter.px(2), blend_colors(theme.foreground, theme.background, kSubtitleMix));

    HFONT sample_font = CreateFontW(-painter.px(kSampleFontHeight), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                    OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
    SelectObject(item.hDC, sample_font);
    int sample_top = card.top + (card.bottom - card.top - 3 * painter.px(kSampleLineHeight)) / 2;
    draw_sample(painter, theme, left + painter.px(kNameColumnWidth), sample_top);
    SelectObject(item.hDC, old_font);
    DeleteObject(sample_font);
    draw_swatches(painter, theme, card);
}

}  // namespace witty
