// MODULE: tests/welcome/welcome_text_test
// RESPONSIBILITY: Render the welcome text through the VT parser and check layout, content and logo margin.
// DEPENDS ON: welcome/welcome_text.h, vt/parser.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/parser.h"
#include "welcome/welcome_text.h"

namespace {

constexpr int kScreenRows = 40;

witty::WelcomeFacts sample_facts(int columns) {
    witty::WelcomeFacts facts;
    facts.columns = columns;
    facts.cpu_percent = 24;
    facts.ram_used_megabytes = 7987;
    facts.ram_total_megabytes = 16000;
    facts.gpu_percent = 8;
    return facts;
}

// One screen row as UTF-8-free ASCII: every non-ASCII cell becomes '#', blanks stay ' '.
std::string row_text(const witty::Screen& screen, int row, int columns) {
    std::string text;
    for (int column = 0; column < columns; ++column) {
        char32_t codepoint = screen.cell_at(column, row).codepoint;
        if (codepoint == 0) {
            text += ' ';
        } else if (codepoint < 128) {
            text += static_cast<char>(codepoint);
        } else {
            text += '#';
        }
    }
    return text;
}

bool screen_contains(const witty::Screen& screen, int columns, const std::string& part) {
    for (int row = 0; row < kScreenRows; ++row) {
        if (row_text(screen, row, columns).find(part) != std::string::npos) {
            return true;
        }
    }
    return false;
}

int test_wide_screen_keeps_the_logo_margin_free() {
    witty::Screen screen(110, kScreenRows);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed(witty::build_welcome_text(sample_facts(110)));
    for (int row = 0; row < witty::kLogoRows; ++row) {
        std::string margin = row_text(screen, row, witty::kLogoColumns);
        CHECK(margin == std::string(static_cast<size_t>(witty::kLogoColumns), ' '));
    }
    CHECK(screen.cell_at(witty::kLogoColumns + 2, 0).codepoint != 0);
    return 0;
}

int test_wide_screen_content() {
    witty::Screen screen(110, kScreenRows);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed(witty::build_welcome_text(sample_facts(110)));
    CHECK(screen_contains(screen, 110, "GPU-accelererad rendering"));
    CHECK(screen_contains(screen, 110, "witty --info"));
    CHECK(screen_contains(screen, 110, std::string("Witty v") + witty::kWittyVersion));
    CHECK(screen_contains(screen, 110, "CPU "));
    CHECK(screen_contains(screen, 110, "24%"));
    CHECK(screen_contains(screen, 110, "7.8 / 16 GB"));
    CHECK(screen_contains(screen, 110, "8%"));
    return 0;
}

int test_narrow_screen_stacks_everything_inside_the_width() {
    witty::Screen screen(80, kScreenRows);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed(witty::build_welcome_text(sample_facts(80)));
    CHECK(screen_contains(screen, 80, "Tabs, panes och sessioner"));
    CHECK(screen_contains(screen, 80, "GPU "));
    CHECK(!witty::welcome_has_logo_margin(80));
    CHECK(screen.cell_at(2, 0).codepoint != 0);
    return 0;
}

int test_tiny_screen_has_no_art_and_no_box() {
    witty::Screen screen(45, kScreenRows);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed(witty::build_welcome_text(sample_facts(45)));
    CHECK(screen_contains(screen, 45, std::string("Witty v") + witty::kWittyVersion));
    CHECK(screen_contains(screen, 45, "Platform:"));
    CHECK(row_text(screen, 0, 45).find(std::string("Witty v") + witty::kWittyVersion) == 0);  // plain headline instead of the pixel title
    return 0;
}

int test_code_lines_are_shown_only_when_known() {
    witty::WelcomeFacts facts = sample_facts(110);
    facts.code_lines = 12345;
    witty::Screen with_lines(110, kScreenRows);
    witty::Parser first_parser(with_lines, [](const std::string&) {});
    first_parser.feed(witty::build_welcome_text(facts));
    CHECK(screen_contains(with_lines, 110, "12345 lines of C++"));
    witty::Screen without_lines(110, kScreenRows);
    witty::Parser second_parser(without_lines, [](const std::string&) {});
    second_parser.feed(witty::build_welcome_text(sample_facts(110)));
    CHECK(!screen_contains(without_lines, 110, "lines of C++"));
    return 0;
}

int test_unknown_values_show_n_a() {
    witty::WelcomeFacts facts = sample_facts(110);
    facts.gpu_percent = -1;
    facts.ram_total_megabytes = 0;
    witty::Screen screen(110, kScreenRows);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed(witty::build_welcome_text(facts));
    CHECK(screen_contains(screen, 110, "n/a"));
    return 0;
}

int test_text_ends_with_a_blank_line_and_uses_crlf() {
    std::string text = witty::build_welcome_text(sample_facts(110));
    CHECK(text.size() > 4 && text.compare(text.size() - 4, 4, "\r\n\r\n") == 0);
    CHECK(text.find('\n') != std::string::npos);
    for (size_t at = text.find('\n'); at != std::string::npos; at = text.find('\n', at + 1)) {
        CHECK(at > 0 && text[at - 1] == '\r');
    }
    return 0;
}

}  // namespace

int main() {
    int failures = test_wide_screen_keeps_the_logo_margin_free() + test_wide_screen_content() +
                   test_narrow_screen_stacks_everything_inside_the_width() + test_tiny_screen_has_no_art_and_no_box() +
                   test_code_lines_are_shown_only_when_known() + test_unknown_values_show_n_a() + test_text_ends_with_a_blank_line_and_uses_crlf();
    return failures == 0 ? 0 : 1;
}
