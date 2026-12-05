// MODULE: tests/vt/fuzz_parser_test
// RESPONSIBILITY: Feed hostile and random bytes to the parser and check the screen stays valid.
// DEPENDS ON: vt/parser.h, fuzz_bytes.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "fuzz_bytes.h"
#include "vt/parser.h"

namespace {

bool cursor_is_inside(const witty::Screen& screen) {
    return screen.cursor_column() >= 0 && screen.cursor_column() < screen.columns() && screen.cursor_row() >= 0 &&
           screen.cursor_row() < screen.rows();
}

int test_random_bytes_never_break_the_screen() {
    witty_test::FuzzBytes fuzz(12345);
    const std::string favorites = "\x1b[];?0123456789~_\\ \x07 HJKLMPSTXabcdfhlmnqrsu";
    for (int round = 0; round < 300; ++round) {
        witty::Screen screen(30, 10);
        witty::Parser parser(screen, [](const std::string&) {});
        for (int piece = 0; piece < 6; ++piece) {
            parser.feed(fuzz.bytes(1 + fuzz.below(1500), favorites));
            CHECK(cursor_is_inside(screen));
            if (piece == 3) {
                screen.resize(5 + static_cast<int>(fuzz.below(40)), 2 + static_cast<int>(fuzz.below(20)));
                CHECK(cursor_is_inside(screen));
            }
        }
    }
    return 0;
}

int test_huge_numbers_are_harmless() {
    witty::Screen screen(30, 10);
    witty::Parser parser(screen, [](const std::string&) {});
    const char* sequences[] = {
        "\x1b[99999999999999999999;99999999999999999999H",
        "\x1b[2147483647C",
        "\x1b[2147483647A",
        "\x1b[2147483647S",
        "\x1b[2147483647T",
        "\x1b[2147483647L",
        "\x1b[2147483647M",
        "\x1b[2147483647@",
        "\x1b[2147483647P",
        "\x1b[2147483647X",
        "x\x1b[2147483647b",
        "\x1b[0;0r",
        "\x1b[999999;1;99999r",
        "\x1b[8;99999;99999t",
        "\x1b[1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1;1m",
        "\x1b]8;;\x07",
        "\x1b[?2147483647h",
    };
    for (const char* sequence : sequences) {
        parser.feed(sequence);
        CHECK(cursor_is_inside(screen));
    }
    return 0;
}

int test_a_very_long_string_sequence_is_cut_off() {
    witty::Screen screen(30, 10);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b]0;" + std::string(5 * 1024 * 1024, 'x'));
    parser.feed("\x07ok");
    CHECK(cursor_is_inside(screen));
    return 0;
}

}  // namespace

int main() {
    int failures = test_random_bytes_never_break_the_screen() + test_huge_numbers_are_harmless() +
                   test_a_very_long_string_sequence_is_cut_off();
    return failures == 0 ? 0 : 1;
}
