// MODULE: tests/settings_ui/settings_panel_test
// RESPONSIBILITY: Test the painted settings window without a window system: model, clicks, keys, saving (temporary witty.conf only).
// DEPENDS ON: settings_ui/settings_panel.h, settings_ui/panel_text.h, render/pixel_canvas.h
// EXPOSES: main
#include <filesystem>
#include <fstream>
#include <sstream>

#include "check.h"
#include "render/freetype_font.h"
#include "render/font_locator_posix.h"
#include "settings_ui/panel_text.h"
#include "settings_ui/settings_panel.h"

namespace {

using witty::PanelKey;
using witty::SettingsPanel;

std::filesystem::path temp_conf(const char* name, const std::string& text) {
    std::filesystem::path folder = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    std::ofstream(folder / "witty.conf") << text;
    return folder / "witty.conf";
}

std::string file_text(const std::filesystem::path& path) {
    std::ifstream file(path);
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

witty::PanelMetrics metrics() {
    witty::PanelMetrics m;
    m.char_width = 9;
    m.line_height = 18;
    return m;
}

int category_y(const SettingsPanel& panel, int position) {
    return panel.layout().categories.y + position * metrics().row_height() + 3;
}

int row_y(const SettingsPanel& panel, int row) { return panel.layout().list.y + row * metrics().row_height() + 3; }

int test_text_helpers() {
    CHECK(witty::decode_utf8("a\xC3\xA5").size() == 2);
    CHECK(witty::decode_utf8("\xFF")[0] == 0xFFFD);
    std::string text = "a\xC3\xA5z";
    CHECK(witty::previous_char_start(text, 3) == 1);
    CHECK(witty::next_char_start(text, 1) == 3);
    CHECK(witty::wrap_text("aa bb cc", 5).size() == 2);
    CHECK(witty::sanitize_line("a\nb") == "a b");
    return 0;
}

int test_layout_has_room() {
    witty::PanelLayout layout = witty::compute_layout(960, 680, metrics());
    CHECK(layout.list.height > 0 && layout.editor.bottom() <= 680 && layout.gallery.height > 0);
    CHECK(layout.folder_button.bottom() <= layout.gallery_footer.bottom());
    return 0;
}

int test_choice_click_saves() {
    std::filesystem::path path = temp_conf("witty_panel_choice", "");
    SettingsPanel panel(path);
    panel.resize(960, 680, metrics());
    panel.mouse_down(20, category_y(panel, 2));  // Cursor
    CHECK(panel.model().specs()[static_cast<size_t>(panel.model().selected())].key == "cursor_shape");
    const witty::SettingSpec& spec = panel.model().specs()[static_cast<size_t>(panel.model().selected())];
    witty::EditorRects rects = witty::compute_editor_rects(panel.layout().editor, spec, metrics());
    panel.mouse_down(rects.choices[2].x + 3, rects.choices[2].y + 3);  // beam
    CHECK(file_text(path).find("cursor_shape beam") != std::string::npos);
    panel.mouse_down(rects.reset.x + 3, rects.reset.y + 3);
    CHECK(file_text(path).find("cursor_shape") == std::string::npos);
    return 0;
}

int test_typing_saves_on_enter_and_refuses_bad_value() {
    std::filesystem::path path = temp_conf("witty_panel_typing", "# my comment\n");
    SettingsPanel panel(path);
    panel.resize(960, 680, metrics());
    panel.mouse_down(20, category_y(panel, 0));  // Font
    panel.mouse_down(panel.layout().list.x + 5, row_y(panel, 1));  // Font size
    const witty::SettingSpec& spec = panel.model().specs()[static_cast<size_t>(panel.model().selected())];
    CHECK(spec.key == "font_size");
    witty::EditorRects rects = witty::compute_editor_rects(panel.layout().editor, spec, metrics());
    panel.mouse_down(rects.edit.x + 5, rects.edit.y + 5);
    CHECK(panel.focus() == witty::PanelFocus::Edit);
    panel.key(PanelKey::End);
    for (int step = 0; step < 6; ++step) {
        panel.key(PanelKey::Backspace);
    }
    panel.text_input("22");
    panel.key(PanelKey::Enter);
    CHECK(file_text(path).find("font_size 22") != std::string::npos);
    CHECK(file_text(path).find("# my comment") != std::string::npos);
    panel.mouse_down(rects.edit.x + 5, rects.edit.y + 5);
    panel.key(PanelKey::End);
    panel.key(PanelKey::Backspace);
    panel.key(PanelKey::Backspace);
    panel.text_input("abc");
    panel.key(PanelKey::Enter);
    CHECK(panel.model().message_is_error());
    CHECK(file_text(path).find("font_size 22") != std::string::npos);
    return 0;
}

int test_theme_card_click_and_search() {
    std::filesystem::path path = temp_conf("witty_panel_theme", "");
    SettingsPanel panel(path);
    panel.resize(960, 680, metrics());
    panel.mouse_down(20, category_y(panel, 4));  // Theme
    CHECK(panel.model().gallery_visible());
    panel.mouse_down(panel.layout().gallery.x + 10, panel.layout().gallery.y + metrics().row_height() * 4);
    CHECK(file_text(path).find("theme ") != std::string::npos);
    panel.mouse_down(panel.layout().search.x + 3, panel.layout().search.y + 3);
    panel.text_input("scroll");
    CHECK(!panel.model().gallery_visible() && !panel.model().shown().empty());
    panel.key(PanelKey::Escape);
    CHECK(panel.model().search().empty());
    return 0;
}

int test_other_save_is_noticed_and_paint_works() {
    std::filesystem::path path = temp_conf("witty_panel_reload", "");
    SettingsPanel panel(path);
    panel.resize(960, 680, metrics());
    std::ofstream(path) << "font_size 31\nbogus line that is long enough to change the size\n";
    panel.tick();
    int font_size = panel.model().value_of(witty::find_setting(panel.model().specs(), "font_size")) == "31" ? 1 : 0;
    CHECK(font_size == 1);
    witty::FreetypeFont font;
    std::string error;
    CHECK(font.load(witty::find_font_file("", false), "", 15, error));
    witty::PixelCanvas canvas;
    canvas.resize(960, 680);
    panel.paint(canvas, font);
    CHECK(canvas.pixel_at(500, 400) != 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_text_helpers() + test_layout_has_room() + test_choice_click_saves() +
                   test_typing_saves_on_enter_and_refuses_bad_value() + test_theme_card_click_and_search() +
                   test_other_save_is_noticed_and_paint_works();
    return failures == 0 ? 0 : 1;
}
