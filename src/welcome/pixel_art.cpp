// MODULE: welcome/pixel_art
// RESPONSIBILITY: Implementation of the title and invader drawings.
// DEPENDS ON: welcome/pixel_art.h, welcome/terminal_text.h
// EXPOSES: see pixel_art.h
#include "welcome/pixel_art.h"

#include <array>

#include "welcome/terminal_text.h"

namespace witty {

namespace {

// One pixel is two columns wide and one row high, which is square in a terminal cell.
constexpr const char* kFilledPixel = "\xE2\x96\x88\xE2\x96\x88";  // two full blocks
constexpr const char* kEmptyPixel = "  ";
constexpr double kTitleGradientEnd = 0.55;

constexpr std::array<std::array<const char*, 5>, 5> kTitleLetters = {{
    {"X...X", "X...X", "X.X.X", "XX.XX", "X...X"},  // W
    {".X.", "...", ".X.", ".X.", ".X."},            // i
    {".X..", "XXX.", ".X..", ".X..", ".XX."},       // t
    {".X..", "XXX.", ".X..", ".X..", ".XX."},       // t
    {"X..X", "X..X", ".XXX", "...X", "XXX."},       // y
}};

constexpr std::array<const char*, kInvaderRows> kInvaderPixels = {
    "..X.....X..", "...X...X...", "..XXXXXXX..", ".XX.XXX.XX.",
    "XXXXXXXXXXX", "X.XXXXXXX.X", "X.X.....X.X", "...XX.XX...",
};

// Joins the letters of one row with a one pixel gap between them.
std::string title_pixel_row(int row) {
    std::string pixels;
    for (size_t letter = 0; letter < kTitleLetters.size(); ++letter) {
        pixels += letter == 0 ? "" : ".";
        pixels += kTitleLetters[letter][static_cast<size_t>(row)];
    }
    return pixels;
}

std::string colored_row(const std::string& pixels, double row_position, double row_weight, double end_position) {
    std::string line;
    double width = static_cast<double>(pixels.size());
    for (size_t column = 0; column < pixels.size(); ++column) {
        if (pixels[column] != 'X') {
            line += kEmptyPixel;
            continue;
        }
        double position = (static_cast<double>(column) / width * (1.0 - row_weight) + row_position * row_weight) * end_position;
        line += foreground_code(gradient_color(position)) + kFilledPixel;
    }
    return line + kResetCode;
}

}  // namespace

std::vector<std::string> title_art() {
    std::vector<std::string> rows;
    for (int row = 0; row < kTitleRows; ++row) {
        rows.push_back(colored_row(title_pixel_row(row), 0.0, 0.0, kTitleGradientEnd));
    }
    return rows;
}

std::vector<std::string> invader_art() {
    std::vector<std::string> rows;
    for (int row = 0; row < kInvaderRows; ++row) {
        double row_position = static_cast<double>(row) / static_cast<double>(kInvaderRows - 1);
        rows.push_back(colored_row(kInvaderPixels[static_cast<size_t>(row)], row_position, 0.5, 1.0));
    }
    return rows;
}

}  // namespace witty
