// MODULE: tests/welcome/pixel_art_test
// RESPONSIBILITY: Test that the title and the invader have the promised size and are colored.
// DEPENDS ON: welcome/pixel_art.h, welcome/terminal_text.h
// EXPOSES: main
#include <string>
#include <vector>

#include "check.h"
#include "welcome/pixel_art.h"
#include "welcome/terminal_text.h"

namespace {

int test_title_has_the_promised_size() {
    std::vector<std::string> rows = witty::title_art();
    CHECK(static_cast<int>(rows.size()) == witty::kTitleRows);
    for (const std::string& row : rows) {
        CHECK(witty::visible_columns(row) == witty::kTitleColumns);
    }
    return 0;
}

int test_invader_has_the_promised_size() {
    std::vector<std::string> rows = witty::invader_art();
    CHECK(static_cast<int>(rows.size()) == witty::kInvaderRows);
    for (const std::string& row : rows) {
        CHECK(witty::visible_columns(row) == witty::kInvaderColumns);
    }
    return 0;
}

int test_pixels_are_colored_with_truecolor_and_reset_at_the_end() {
    std::vector<std::string> rows = witty::invader_art();
    CHECK(rows[4].find("\x1b[38;2;") != std::string::npos);
    CHECK(rows[4].compare(rows[4].size() - 4, 4, "\x1b[0m") == 0);
    return 0;
}

int test_the_gradient_changes_from_left_to_right_in_the_title() {
    std::string row = witty::title_art()[1];
    size_t first = row.find("\x1b[38;2;");
    size_t last = row.rfind("\x1b[38;2;");
    CHECK(first != std::string::npos && last != first);
    CHECK(row.substr(first, 24) != row.substr(last, 24));
    return 0;
}

}  // namespace

int main() {
    int failures = test_title_has_the_promised_size() + test_invader_has_the_promised_size() +
                   test_pixels_are_colored_with_truecolor_and_reset_at_the_end() +
                   test_the_gradient_changes_from_left_to_right_in_the_title();
    return failures == 0 ? 0 : 1;
}
