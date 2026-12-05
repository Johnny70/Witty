// MODULE: settings_ui/settings_layout
// RESPONSIBILITY: Implementation of the settings window layout and font.
// DEPENDS ON: settings_ui/settings_layout.h
// EXPOSES: see settings_layout.h
#include "settings_ui/settings_layout.h"

#include <algorithm>

namespace witty {

namespace {

constexpr int kMargin = 12;
constexpr int kGap = 8;
constexpr int kSearchHeight = 26;
constexpr int kCategoriesWidth = 150;
constexpr int kEditorHeight = 150;
constexpr int kTitleHeight = 22;
constexpr int kDescriptionHeight = 38;
constexpr int kControlTop = 66;
constexpr int kControlHeight = 28;
constexpr int kMessageTop = 102;
constexpr int kMessageHeight = 44;
constexpr int kCheckboxWidth = 200;
constexpr int kChoiceWidth = 240;
constexpr int kChoiceDropHeight = 200;
constexpr int kEditWidth = 300;
constexpr int kSwatchWidth = 40;
constexpr int kResetWidth = 160;
constexpr int kGalleryFooterHeight = 64;
constexpr int kThemesButtonWidth = 160;
constexpr int kCardHeight = 70;

BOOL CALLBACK set_font_on_child(HWND child, LPARAM font) {
    SendMessageW(child, WM_SETFONT, static_cast<WPARAM>(font), TRUE);
    return TRUE;
}

// The gallery takes the place of the list and the editor; the message, the hint and the folder button sit under it.
void layout_gallery(SettingsState& state, int width, int height) {
    auto px = [&state](int value) { return MulDiv(value, state.dpi, 96); };
    int left = px(kMargin);
    int top = px(kMargin);
    int body_top = top + px(kSearchHeight) + px(kGap);
    int categories_width = px(kCategoriesWidth);
    int right = left + categories_width + px(kGap);
    int right_width = std::max(width - right - left, 0);
    int footer_top = height - top - px(kGalleryFooterHeight);
    int message_top = footer_top - px(kTitleHeight);
    MoveWindow(state.search, left, top, std::max(width - 2 * left, 0), px(kSearchHeight), TRUE);
    MoveWindow(state.categories, left, body_top, categories_width, std::max(height - body_top - top, 0), TRUE);
    MoveWindow(state.gallery, right, body_top, right_width, std::max(message_top - px(kGap) - body_top, 0), TRUE);
    SendMessageW(state.gallery, LB_SETITEMHEIGHT, 0, px(kCardHeight));
    // The scroll bar is only recomputed when the list is told about its top item again; without it the bar can stay hidden.
    LRESULT top_item = SendMessageW(state.gallery, LB_GETTOPINDEX, 0, 0);
    SendMessageW(state.gallery, LB_SETTOPINDEX, static_cast<WPARAM>(top_item), 0);
    SetWindowPos(state.gallery, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    MoveWindow(state.message, right, message_top, right_width, px(kTitleHeight), TRUE);
    int hint_width = std::max(right_width - px(kThemesButtonWidth) - px(kGap), 0);
    MoveWindow(state.themes_hint, right, footer_top, hint_width, px(kGalleryFooterHeight), TRUE);
    MoveWindow(state.themes_folder_button, right + hint_width + px(kGap), footer_top, px(kThemesButtonWidth),
               px(kControlHeight), TRUE);
}

}  // namespace

void layout_controls(SettingsState& state, int width, int height) {
    if (state.gallery_visible) {
        layout_gallery(state, width, height);
        return;
    }
    auto px = [&state](int value) { return MulDiv(value, state.dpi, 96); };
    int left = px(kMargin);
    int top = px(kMargin);
    int search_height = px(kSearchHeight);
    int body_top = top + search_height + px(kGap);
    int categories_width = px(kCategoriesWidth);
    int right = left + categories_width + px(kGap);
    int right_width = std::max(width - right - left, 0);
    int editor_top = height - top - px(kEditorHeight);
    int editor_width = right_width;
    int control_top = editor_top + px(kControlTop);
    int control_height = px(kControlHeight);

    MoveWindow(state.search, left, top, std::max(width - 2 * left, 0), search_height, TRUE);
    MoveWindow(state.categories, left, body_top, categories_width, std::max(height - body_top - top, 0), TRUE);
    MoveWindow(state.list, right, body_top, right_width, std::max(editor_top - px(kGap) - body_top, 0), TRUE);
    MoveWindow(state.title, right, editor_top, editor_width, px(kTitleHeight), TRUE);
    MoveWindow(state.description, right, editor_top + px(kTitleHeight), editor_width, px(kDescriptionHeight), TRUE);
    MoveWindow(state.checkbox, right, control_top, px(kCheckboxWidth), control_height, TRUE);
    MoveWindow(state.choice, right, control_top, px(kChoiceWidth), px(kChoiceDropHeight), TRUE);
    MoveWindow(state.edit, right, control_top, px(kEditWidth), control_height, TRUE);
    MoveWindow(state.swatch, right + px(kEditWidth) + px(kGap), control_top, px(kSwatchWidth), control_height, TRUE);
    MoveWindow(state.reset, right + editor_width - px(kResetWidth), control_top, px(kResetWidth), control_height, TRUE);
    MoveWindow(state.message, right, editor_top + px(kMessageTop), editor_width, px(kMessageHeight), TRUE);
}

void apply_system_font(SettingsState& state) {
    NONCLIENTMETRICSW metrics = {};
    metrics.cbSize = sizeof(metrics);
    if (!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0, static_cast<UINT>(state.dpi))) {
        return;  // keep the old font; the default GUI font is still readable
    }
    HFONT font = CreateFontIndirectW(&metrics.lfMessageFont);
    if (font == nullptr) {
        return;
    }
    EnumChildWindows(state.window, set_font_on_child, reinterpret_cast<LPARAM>(font));
    if (state.font != nullptr) {
        DeleteObject(state.font);
    }
    state.font = font;
}

}  // namespace witty
