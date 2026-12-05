// MODULE: tests/welcome/welcome_usage_test
// RESPONSIBILITY: Test the usage bar lines and that the overwrite text redraws the bars at a row, in both layouts.
// DEPENDS ON: welcome/welcome_usage.h, welcome/welcome_text.h, vt/parser.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/parser.h"
#include "welcome/welcome_text.h"
#include "welcome/welcome_usage.h"

namespace {

constexpr int kScreenRows = 40;

witty::WelcomeFacts facts_with(int columns, int cpu_percent, std::uint64_t used_megabytes, int gpu_percent) {
    witty::WelcomeFacts facts;
    facts.columns = columns;
    facts.cpu_percent = cpu_percent;
    facts.ram_used_megabytes = used_megabytes;
    facts.ram_total_megabytes = 16384;
    facts.gpu_percent = gpu_percent;
    return facts;
}

std::string row_text(const witty::Screen& screen, int row, int first_column, int columns) {
    std::string text;
    for (int column = first_column; column < first_column + columns; ++column) {
        char32_t codepoint = screen.cell_at(column, row).codepoint;
        text += (codepoint == 0 || codepoint >= 128) ? ' ' : static_cast<char>(codepoint);
    }
    return text;
}

bool row_contains(const witty::Screen& screen, int row, const std::string& part) {
    return row_text(screen, row, 0, screen.columns()).find(part) != std::string::npos;
}

int test_three_lines_in_the_order_cpu_ram_gpu() {
    std::vector<std::string> lines = witty::usage_lines(facts_with(110, 50, 8192, 10));
    CHECK(lines.size() == 3);
    CHECK(lines[0].find("CPU") != std::string::npos && lines[0].find("50%") != std::string::npos);
    CHECK(lines[1].find("RAM") != std::string::npos && lines[1].find("8.0 / 16 GB") != std::string::npos);
    CHECK(lines[2].find("GPU") != std::string::npos && lines[2].find("10%") != std::string::npos);
    return 0;
}

int refresh_changes_only_the_bars(int columns) {
    witty::WelcomeFacts before = facts_with(columns, 24, 8192, 8);
    witty::WelcomeScreen written = witty::build_welcome_screen(before);
    witty::Screen screen(columns, kScreenRows);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed(written.text);
    int cursor_row_before = screen.cursor_row();
    CHECK(cursor_row_before == written.end_row);
    CHECK(row_contains(screen, written.usage_first_row, "24%"));

    witty::WelcomeFacts after = facts_with(columns, 7, 9216, 55);
    parser.feed(witty::usage_overwrite_text(written.usage_first_row, written.usage_column, after));
    CHECK(row_contains(screen, written.usage_first_row, "7%"));
    CHECK(!row_contains(screen, written.usage_first_row, "24%"));
    CHECK(row_contains(screen, written.usage_first_row + 1, "9.0 / 16 GB"));
    CHECK(row_contains(screen, written.usage_first_row + 2, "55%"));
    CHECK(screen.cursor_row() == cursor_row_before);  // the cursor is restored
    CHECK(screen.cell_at(written.usage_column, written.usage_first_row).codepoint == U'C');
    return 0;
}

int test_refresh_in_the_wide_layout() { return refresh_changes_only_the_bars(110); }

int test_refresh_in_the_narrow_layout() { return refresh_changes_only_the_bars(80); }

int test_a_shorter_value_leaves_no_old_characters() {
    witty::WelcomeFacts before = facts_with(110, 100, 16000, 100);
    witty::WelcomeScreen written = witty::build_welcome_screen(before);
    witty::Screen screen(110, kScreenRows);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed(written.text);
    parser.feed(witty::usage_overwrite_text(written.usage_first_row, written.usage_column, facts_with(110, 5, 1024, 5)));
    std::string cpu_row = row_text(screen, written.usage_first_row, written.usage_column, 40);
    CHECK(cpu_row.find("100%") == std::string::npos);
    CHECK(cpu_row.find("5%") != std::string::npos);
    return 0;
}

}  // namespace

int main() {
    int failures = test_three_lines_in_the_order_cpu_ram_gpu() + test_refresh_in_the_wide_layout() +
                   test_refresh_in_the_narrow_layout() + test_a_shorter_value_leaves_no_old_characters();
    return failures == 0 ? 0 : 1;
}
