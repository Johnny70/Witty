// MODULE: tests/vt/osc_handler_test
// RESPONSIBILITY: Test OSC strings (title, directory, hyperlinks, colors, clipboard) and BEL through the parser.
// DEPENDS ON: vt/parser.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/parser.h"

namespace {

struct Terminal {
    witty::Screen screen{20, 4};
    std::string replies;
    witty::Parser parser{screen, [this](const std::string& text) { replies += text; }};
};

int test_title_with_bel_and_st_terminators() {
    Terminal terminal;
    terminal.parser.feed("\x1b]0;first\x07");
    CHECK(terminal.screen.host_events().title == "first");
    terminal.parser.feed("\x1b]2;second\x1b\\");
    CHECK(terminal.screen.host_events().title == "second");
    terminal.parser.feed("\x1b]1;icon\x07");
    CHECK(terminal.screen.host_events().title == "second");
    return 0;
}

int test_title_is_sanitized_and_limited() {
    Terminal terminal;
    terminal.parser.feed(std::string("\x1b]0;a\x01") + "b\x7f" + "c\x1b\\");
    CHECK(terminal.screen.host_events().title == "abc");
    terminal.parser.feed("\x1b]0;" + std::string(1000, 'x') + "\x07");
    CHECK(terminal.screen.host_events().title.size() == witty::kMaxTitleBytes);
    terminal.parser.feed("\x1b]0;\xff\xfe ok\x07");
    CHECK(terminal.screen.host_events().title == "\xEF\xBF\xBD\xEF\xBF\xBD ok");
    terminal.parser.feed("\x1b]0;\x07");
    CHECK(terminal.screen.host_events().title.empty());
    return 0;
}

int test_title_does_not_print_text() {
    Terminal terminal;
    terminal.parser.feed("\x1b]0;hidden\x07" "x");
    CHECK(terminal.screen.cell_at(0, 0).codepoint == U'x');
    CHECK(terminal.screen.cursor_column() == 1);
    return 0;
}

int test_working_directory() {
    Terminal terminal;
    terminal.parser.feed("\x1b]7;file://host/C:/Users/my%20dir\x07");
    CHECK(terminal.screen.host_events().working_directory == "/C:/Users/my dir");
    terminal.parser.feed("\x1b]7;http://evil/x\x07");
    CHECK(terminal.screen.host_events().working_directory == "/C:/Users/my dir");
    terminal.parser.feed("\x1b]7;file://host/bad%2\x07");
    CHECK(terminal.screen.host_events().working_directory == "/C:/Users/my dir");
    terminal.parser.feed("\x1b]7;file://host/a%0Ab\x07");
    CHECK(terminal.screen.host_events().working_directory == "/C:/Users/my dir");
    return 0;
}

int test_hyperlink_marks_cells_until_closed() {
    Terminal terminal;
    terminal.parser.feed("a\x1b]8;;https://example.com\x1b\\" "bc\x1b]8;;\x1b\\" "d");
    const witty::Screen& screen = terminal.screen;
    CHECK(screen.cell_at(0, 0).hyperlink == 0);
    CHECK(screen.cell_at(1, 0).hyperlink != 0);
    CHECK(screen.cell_at(1, 0).hyperlink == screen.cell_at(2, 0).hyperlink);
    CHECK(screen.cell_at(3, 0).hyperlink == 0);
    CHECK(screen.hyperlinks().uri(screen.cell_at(1, 0).hyperlink) == "https://example.com");
    return 0;
}

int test_hyperlink_survives_sgr_reset_and_ids_are_shared() {
    Terminal terminal;
    terminal.parser.feed("\x1b]8;id=1;https://a.test\x07" "x\x1b[0my\x1b]8;;\x07" "\x1b]8;id=1;https://a.test\x07" "z");
    const witty::Screen& screen = terminal.screen;
    CHECK(screen.cell_at(0, 0).hyperlink != 0);
    CHECK(screen.cell_at(1, 0).hyperlink == screen.cell_at(0, 0).hyperlink);
    CHECK(screen.cell_at(2, 0).hyperlink == screen.cell_at(0, 0).hyperlink);
    return 0;
}

int test_hyperlink_with_control_character_or_without_separator_is_rejected() {
    Terminal terminal;
    terminal.parser.feed("\x1b]8;;https://a.test/\x01x\x07" "q");
    CHECK(terminal.screen.cell_at(0, 0).hyperlink == 0);
    terminal.parser.feed("\x1b]8;https://a.test\x07" "r");
    CHECK(terminal.screen.cell_at(1, 0).hyperlink == 0);
    return 0;
}

int test_hyperlink_is_cleared_by_full_reset() {
    Terminal terminal;
    terminal.parser.feed("\x1b]8;;https://a.test\x07\x1b" "cx");
    CHECK(terminal.screen.cell_at(0, 0).hyperlink == 0);
    return 0;
}

int test_color_queries() {
    Terminal terminal;
    terminal.parser.feed("\x1b]10;?\x07");
    CHECK(terminal.replies == "\x1b]10;rgb:cccc/cccc/cccc\x1b\\");
    terminal.replies.clear();
    terminal.parser.feed("\x1b]11;?\x1b\\");
    CHECK(terminal.replies == "\x1b]11;rgb:0c0c/0c0c/0c0c\x1b\\");
    terminal.replies.clear();
    terminal.parser.feed("\x1b]12;?\x07");
    CHECK(terminal.replies == "\x1b]12;rgb:cccc/cccc/cccc\x1b\\");
    terminal.replies.clear();
    terminal.parser.feed("\x1b]11;red\x07");
    CHECK(terminal.replies.empty());
    return 0;
}

int test_clipboard_write_only() {
    Terminal terminal;
    terminal.parser.feed("\x1b]52;c;aGVsbG8=\x07");
    CHECK(terminal.screen.host_events().clipboard_write.has_value());
    CHECK(terminal.screen.host_events().clipboard_write.value() == "hello");
    terminal.screen.host_events().clipboard_write.reset();
    terminal.parser.feed("\x1b]52;c;?\x07");
    CHECK(!terminal.screen.host_events().clipboard_write.has_value());
    CHECK(terminal.replies.empty());
    terminal.parser.feed("\x1b]52;c;not base64!\x07");
    CHECK(!terminal.screen.host_events().clipboard_write.has_value());
    terminal.parser.feed("\x1b]52;c;bGluZTEKbGluZTI=\x07");
    CHECK(terminal.screen.host_events().clipboard_write.value() == "line1\nline2");
    terminal.parser.feed("\x1b]52;c;aGk=\x07");
    CHECK(terminal.screen.host_events().clipboard_write.value() == "hi");
    return 0;
}

int test_unknown_and_malformed_osc_are_ignored() {
    Terminal terminal;
    terminal.parser.feed("\x1b]999;x\x07\x1b];\x07\x1b]abc;x\x07\x1b]\x07" "k");
    CHECK(terminal.screen.cell_at(0, 0).codepoint == U'k');
    CHECK(terminal.screen.host_events().title.empty() && terminal.replies.empty());
    return 0;
}

int test_bell_is_counted_and_not_printed() {
    Terminal terminal;
    terminal.parser.feed("a\x07\x07" "b");
    CHECK(terminal.screen.host_events().bell_count == 2);
    CHECK(terminal.screen.cell_at(1, 0).codepoint == U'b');
    terminal.parser.feed("\x1b]0;t\x07");
    CHECK(terminal.screen.host_events().bell_count == 2);
    return 0;
}

}  // namespace

int test_prompt_marks() {
    Terminal terminal;
    terminal.parser.feed("\x1b]133;A\x07$ one\r\n\x1b]133;A\x07$ two\r\n");
    std::vector<int> lines = terminal.screen.prompt_lines();
    CHECK(lines.size() == 2 && lines[0] == 0 && lines[1] == 1);
    terminal.parser.feed("\x1b]133;A\x07\x1b]133;A\x07");  // same line twice: one mark
    CHECK(terminal.screen.prompt_lines().size() == 3);
    terminal.parser.feed("\x1b]133;B\x07\x1b]133;D;0\x07");  // other letters are ignored
    CHECK(terminal.screen.prompt_lines().size() == 3);
    terminal.parser.feed("a\r\nb\r\nc\r\nd\r\n");  // scrolling keeps the marks on the same text
    CHECK(terminal.screen.prompt_lines()[0] == 0);
    terminal.parser.feed("\x1b[?1049h\x1b]133;A\x07");
    CHECK(terminal.screen.prompt_lines().empty());
    terminal.parser.feed("\x1b[?1049l");
    CHECK(terminal.screen.prompt_lines().size() == 3);
    return 0;
}

int main() {
    int failures = test_title_with_bel_and_st_terminators() + test_title_is_sanitized_and_limited() +
                   test_title_does_not_print_text() + test_working_directory() +
                   test_hyperlink_marks_cells_until_closed() +
                   test_hyperlink_survives_sgr_reset_and_ids_are_shared() +
                   test_hyperlink_with_control_character_or_without_separator_is_rejected() +
                   test_hyperlink_is_cleared_by_full_reset() + test_color_queries() +
                   test_clipboard_write_only() + test_unknown_and_malformed_osc_are_ignored() +
                   test_bell_is_counted_and_not_printed() + test_prompt_marks();
    return failures == 0 ? 0 : 1;
}
