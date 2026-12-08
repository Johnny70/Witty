// MODULE: settings_ui/settings_panel
// RESPONSIBILITY: The whole painted settings window as one object without a window system: it takes mouse, key and text events and paints itself into a pixel canvas.
// DEPENDS ON: settings_ui/settings_model.h, settings_ui/panel_layout.h, settings_ui/panel_canvas.h
// EXPOSES: PanelKey, PanelFocus, SettingsPanel
#pragma once

#include <filesystem>
#include <functional>
#include <string>

#include "render/glyph_source.h"
#include "render/pixel_canvas.h"
#include "settings_ui/panel_canvas.h"
#include "settings_ui/panel_layout.h"
#include "settings_ui/settings_model.h"

namespace witty {

enum class PanelKey { Enter, Escape, Backspace, Delete, Left, Right, Up, Down, Home, End, PageUp, PageDown, Tab };
enum class PanelFocus { None, Search, Edit };

class SettingsPanel {
public:
    explicit SettingsPanel(const std::filesystem::path& config_path) : model_(config_path) {}

    // The size of the window and of one character of the font, in pixels.
    void resize(int width, int height, const PanelMetrics& metrics);

    void mouse_down(int x, int y);
    void wheel(int x, int y, int lines);  // positive = scroll down
    void key(PanelKey key);
    void text_input(const std::string& text);  // typed or pasted UTF-8
    // Call about every 500 ms: blinks the caret and notices a witty.conf saved by someone else.
    void tick();

    // True once after something changed that needs a new picture.
    bool take_repaint();
    void paint(PixelCanvas& canvas, GlyphSource& font);

    // What the buttons "Open witty.conf" and "Open themes folder" do (set by the window).
    std::function<void()> open_conf_file;
    std::function<void()> open_themes_folder;

    SettingsModel& model() { return model_; }
    PanelFocus focus() const { return focus_; }
    const std::string& edit_text() const { return edit_text_; }
    const PanelLayout& layout() const { return layout_; }

private:
    int visible_rows() const;
    void clamp_scroll();
    void ensure_selected_visible();
    void load_edit_text();
    void leave_edit();
    void move_selection(int step);
    bool click_editor(int x, int y);
    bool click_gallery(int x, int y);
    void edit_key(std::string& text, size_t& cursor, PanelKey key);
    void after_model_change();

    void paint_search(PanelCanvas& canvas);
    void paint_categories(PanelCanvas& canvas);
    void paint_list(PanelCanvas& canvas);
    void paint_editor(PanelCanvas& canvas);
    void paint_gallery(PanelCanvas& canvas);
    void paint_button(PanelCanvas& canvas, const Rect& rect, const std::string& label, bool enabled);
    void paint_text_box(PanelCanvas& canvas, const Rect& rect, const std::string& text, size_t cursor, bool focused,
                        const std::string& placeholder);

    SettingsModel model_;
    PanelMetrics metrics_;
    PanelLayout layout_;
    int width_ = 0;
    int height_ = 0;
    PanelFocus focus_ = PanelFocus::None;
    std::string search_text_;
    size_t search_cursor_ = 0;
    std::string edit_text_;
    size_t edit_cursor_ = 0;
    bool caret_on_ = true;
    int list_scroll_ = 0;     // first row shown
    int gallery_scroll_ = 0;  // pixels
    bool repaint_ = true;
};

}  // namespace witty
