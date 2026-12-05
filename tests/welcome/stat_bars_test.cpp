// MODULE: tests/welcome/stat_bars_test
// RESPONSIBILITY: Test the usage bars and the text of their values.
// DEPENDS ON: welcome/stat_bars.h, welcome/terminal_text.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "welcome/stat_bars.h"
#include "welcome/terminal_text.h"

namespace {

int count_of(const std::string& text, const std::string& part) {
    int count = 0;
    for (size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + part.size())) {
        ++count;
    }
    return count;
}

int test_percent_text() {
    CHECK(witty::percent_text(24) == "24%");
    CHECK(witty::percent_text(0) == "0%");
    CHECK(witty::percent_text(250) == "100%");
    CHECK(witty::percent_text(-1) == "n/a");
    return 0;
}

int test_memory_text_rounds_the_way_a_person_reads_it() {
    CHECK(witty::memory_text(7987, 16000) == "7.8 / 16 GB");
    CHECK(witty::memory_text(0, 8192) == "0.0 / 8 GB");
    CHECK(witty::memory_text(1024, 0) == "n/a");
    return 0;
}

int test_the_bar_has_the_given_width_and_label() {
    std::string line = witty::stat_bar_line("CPU", 50, "50%", 12);
    CHECK(witty::visible_columns(line) == 4 + 12 + 1 + 3);
    CHECK(line.find("CPU ") != std::string::npos);
    CHECK(count_of(line, "\xE2\x96\x88") == 12);
    return 0;
}

int test_filled_cells_follow_the_percent() {
    std::string half = witty::stat_bar_line("RAM", 50, "x", 10);
    std::string full = witty::stat_bar_line("RAM", 100, "x", 10);
    std::string empty = witty::stat_bar_line("RAM", 0, "x", 10);
    std::string unknown = witty::stat_bar_line("RAM", -1, "x", 10);
    CHECK(count_of(half, "\x1b[38;2;55;60;75m") == 5);
    CHECK(count_of(full, "\x1b[38;2;55;60;75m") == 0);
    CHECK(count_of(empty, "\x1b[38;2;55;60;75m") == 10);
    CHECK(count_of(unknown, "\x1b[38;2;55;60;75m") == 10);
    return 0;
}

int test_a_one_cell_bar_does_not_divide_by_zero() {
    std::string line = witty::stat_bar_line("GPU", 100, "100%", 1);
    CHECK(witty::visible_columns(line) == 4 + 1 + 1 + 4);
    return 0;
}

}  // namespace

int main() {
    int failures = test_percent_text() + test_memory_text_rounds_the_way_a_person_reads_it() +
                   test_the_bar_has_the_given_width_and_label() + test_filled_cells_follow_the_percent() +
                   test_a_one_cell_bar_does_not_divide_by_zero();
    return failures == 0 ? 0 : 1;
}
