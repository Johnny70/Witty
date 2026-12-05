// MODULE: tests/render/dwrite_font_test
// RESPONSIBILITY: Test font selection and cell metrics of DwriteFont.
// DEPENDS ON: render/dwrite_font.h
// EXPOSES: main
#include <stdexcept>

#include "check.h"
#include "render/dwrite_font.h"

namespace {

int test_metrics_are_positive_and_scale_with_size() {
    witty::DwriteFont small_font(12.0f, L"");
    witty::DwriteFont large_font(24.0f, L"");
    CHECK(small_font.cell_width() > 0.0f && small_font.cell_height() > 0.0f);
    CHECK(large_font.cell_width() > small_font.cell_width());
    CHECK(large_font.cell_height() > small_font.cell_height());
    CHECK(small_font.regular() != nullptr && small_font.bold() != nullptr);
    CHECK(small_font.italic() != nullptr && small_font.bold_italic() != nullptr);
    CHECK(small_font.format_for(true, true) == small_font.bold_italic());
    CHECK(small_font.format_for(false, true) == small_font.italic());
    CHECK(small_font.format_for(true, false) == small_font.bold());
    CHECK(small_font.format_for(false, false) == small_font.regular());
    return 0;
}

int test_non_positive_size_throws() {
    bool threw = false;
    try {
        witty::DwriteFont font(0.0f, L"");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    return 0;
}

}  // namespace

int main() {
    int failures = test_metrics_are_positive_and_scale_with_size() + test_non_positive_size_throws();
    return failures == 0 ? 0 : 1;
}
