// MODULE: tests/vt/csi_reports_test
// RESPONSIBILITY: Test the terminal replies (DSR, DA1, DA2, XTVERSION) through the parser.
// DEPENDS ON: vt/parser.h, vt/csi_reports.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/csi_reports.h"
#include "vt/parser.h"

namespace {

std::string reply_to(witty::Screen& screen, const std::string& input) {
    std::string replies;
    witty::Parser parser(screen, [&](const std::string& text) { replies += text; });
    parser.feed(input);
    return replies;
}

int test_status_report() {
    witty::Screen screen(10, 3);
    CHECK(reply_to(screen, "\x1b[5n") == "\x1b[0n");
    return 0;
}

int test_cursor_position_reports() {
    witty::Screen screen(10, 5);
    CHECK(reply_to(screen, "\x1b[3;4H\x1b[6n") == "\x1b[3;4R");
    CHECK(reply_to(screen, "\x1b[?6n") == "\x1b[?3;4;1R");
    return 0;
}

int test_device_attributes() {
    witty::Screen screen(10, 3);
    CHECK(reply_to(screen, "\x1b[c") == "\x1b[?1;0c");
    CHECK(reply_to(screen, "\x1b[0c") == "\x1b[?1;0c");
    CHECK(reply_to(screen, "\x1b[>c") == "\x1b[>1;10;0c");
    CHECK(reply_to(screen, "\x1b[>0c") == "\x1b[>1;10;0c");
    return 0;
}

int test_xtversion() {
    witty::Screen screen(10, 3);
    CHECK(reply_to(screen, "\x1b[>q") == std::string("\x1bP>|") + witty::kTerminalVersionName + "\x1b\\");
    CHECK(reply_to(screen, "\x1b[>0q") == std::string("\x1bP>|") + witty::kTerminalVersionName + "\x1b\\");
    return 0;
}

int test_printer_status() {
    witty::Screen screen(10, 3);
    CHECK(reply_to(screen, "\x1b[?15n") == "\x1b[?13n");
    return 0;
}

int test_unknown_queries_get_no_reply_and_do_not_move_the_cursor() {
    witty::Screen screen(10, 3);
    CHECK(reply_to(screen, "\x1b[9n\x1b[?99n\x1b[1c\x1b[>5c\x1b[>7q\x1b[=c").empty());
    CHECK(screen.cursor_row() == 0 && screen.cursor_column() == 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_status_report() + test_cursor_position_reports() +
                   test_device_attributes() + test_xtversion() + test_printer_status() +
                   test_unknown_queries_get_no_reply_and_do_not_move_the_cursor();
    return failures == 0 ? 0 : 1;
}
