// MODULE: tests/render/cell_resolver_test
// RESPONSIBILITY: Test how screen cells become drawable cells (hyperlink marking).
// DEPENDS ON: render/cell_resolver.h, vt/parser.h
// EXPOSES: main
#include "check.h"
#include "render/cell_resolver.h"
#include "vt/parser.h"

namespace {

int test_linked_cells_get_a_dotted_underline() {
    witty::Screen screen(10, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("a\x1b]8;;https://a.test\x07" "b\x1b]8;;\x07" "c\x1b[4md");
    witty::FrameView view;
    view.screen = &screen;
    std::vector<witty::ResolvedCell> row = witty::resolve_row(view, 0);
    CHECK(row[0].underline == witty::UnderlineStyle::None);
    CHECK(row[1].underline == witty::UnderlineStyle::Dotted);
    CHECK(row[2].underline == witty::UnderlineStyle::None);
    CHECK(row[3].underline == witty::UnderlineStyle::Single);
    return 0;
}

int test_explicit_underline_wins_over_link_marking() {
    witty::Screen screen(10, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[4:3m\x1b]8;;https://a.test\x07" "x");
    witty::FrameView view;
    view.screen = &screen;
    CHECK(witty::resolve_row(view, 0)[0].underline == witty::UnderlineStyle::Curly);
    return 0;
}

int test_theme_selection_colors_replace_the_swap() {
    witty::Screen screen(10, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("abc");
    witty::Theme theme = screen.theme();
    theme.selection_background = witty::Rgb{1, 2, 3};
    screen.set_theme(theme);
    witty::Selection selection;
    selection.start({screen.scrollback_lines(), 0});
    selection.extend({screen.scrollback_lines(), 1});
    witty::FrameView view;
    view.screen = &screen;
    view.selection = &selection;
    std::vector<witty::ResolvedCell> row = witty::resolve_row(view, 0);
    CHECK(witty::same_color(row[0].colors.background, witty::color_from_rgb(witty::Rgb{1, 2, 3})));
    CHECK(witty::same_color(row[0].colors.foreground, witty::color_from_rgb(theme.foreground)));
    CHECK(witty::same_color(row[2].colors.background, witty::color_from_rgb(theme.background)));
    return 0;
}

int test_theme_cursor_color_fills_the_block_cursor() {
    witty::Screen screen(10, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("ab[1;1H");
    witty::Theme theme = screen.theme();
    theme.cursor = witty::Rgb{9, 8, 7};
    screen.set_theme(theme);
    witty::FrameView view;
    view.screen = &screen;
    std::vector<witty::ResolvedCell> row = witty::resolve_row(view, 0);
    CHECK(witty::same_color(row[0].colors.background, witty::color_from_rgb(witty::Rgb{9, 8, 7})));
    CHECK(witty::same_color(row[0].colors.foreground, witty::color_from_rgb(theme.background)));
    CHECK(witty::same_color(row[1].colors.background, witty::color_from_rgb(theme.background)));
    return 0;
}

}  // namespace

int main() {
    int failures = test_theme_selection_colors_replace_the_swap() + test_theme_cursor_color_fills_the_block_cursor() +
                   test_linked_cells_get_a_dotted_underline() + test_explicit_underline_wins_over_link_marking();
    return failures == 0 ? 0 : 1;
}
