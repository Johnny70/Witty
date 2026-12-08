// MODULE: welcome/welcome_text
// RESPONSIBILITY: Implementation of build_welcome_screen and build_welcome_text.
// DEPENDS ON: welcome/welcome_text.h, welcome/welcome_usage.h
// EXPOSES: see welcome_text.h
#include "welcome/welcome_text.h"

#include <vector>

#include "welcome/pixel_art.h"
#include "welcome/terminal_text.h"
#include "welcome/welcome_usage.h"

namespace witty {

namespace {

constexpr int kTextMargin = 2;
constexpr int kLogoGap = 2;
constexpr int kBoxInnerColumns = 44;
constexpr int kNoArtMinimumColumns = 50;
constexpr size_t kSubtitleRow = 6;
constexpr Rgb kHeadlineColor = {120, 200, 255};
constexpr Rgb kTextColor = {215, 220, 235};
constexpr Rgb kAccentColor = {90, 230, 160};
constexpr Rgb kPromptColor = {255, 230, 90};
constexpr Rgb kBoxColor = {110, 140, 220};

const char* const kFeatures[] = {"GPU-accelererad rendering", "Unicode & TrueColor (24-bit)",
                                 "Tabs, panes och sessioner", "Kitty-kompatibla funktioner",
                                 "Byggd fr\xC3\xA5n manualen \xE2\x80\x93 med AI"};
#ifdef _WIN32
constexpr const char* kPlatformLine = "Platform:    Windows (Direct3D 11)";
constexpr const char* kRendererLine = "Renderer:    DirectWrite, GPU";
constexpr const char* kTerminalKind = "A Windows terminal";
#else
constexpr const char* kPlatformLine = "Platform:    Linux (SDL2)";
constexpr const char* kRendererLine = "Renderer:    FreeType, CPU";
constexpr const char* kTerminalKind = "A Linux terminal";
#endif
const char* const kBoxLines[] = {kPlatformLine, kRendererLine, "Inspired by: Kitty",
                                 "Method:      Independent implementation"};

std::string colored(const Rgb& color, const std::string& text) { return foreground_code(color) + text + kResetCode; }

std::string repeated(const std::string& piece, int count) {
    std::string text;
    for (int index = 0; index < count; ++index) {
        text += piece;
    }
    return text;
}

std::string moved_to_column(int zero_based_column) { return "\x1b[" + std::to_string(zero_based_column + 1) + "G"; }

std::string margin() { return std::string(kTextMargin, ' '); }

std::vector<std::string> feature_lines() {
    std::vector<std::string> lines;
    for (const char* feature : kFeatures) {
        lines.push_back(colored(kAccentColor, "\xE2\x9C\x93 ") + colored(kTextColor, feature));
    }
    return lines;
}

// The plain lines of the info block (also used without a frame on tiny screens).
std::vector<std::string> info_contents(const WelcomeFacts& facts) {
    std::vector<std::string> contents = {colored(kHeadlineColor, std::string("Witty v") + kWittyVersion)};
    for (const char* line : kBoxLines) {
        contents.push_back(colored(kTextColor, line));
    }
    if (facts.code_lines > 0) {
        contents.push_back(colored(kTextColor, "Code:        " + std::to_string(facts.code_lines) + " lines of C++"));
    }
    contents.push_back(colored(kTextColor, "Status:      ") + colored(kAccentColor, "\xE2\x9C\x93 Running"));
    return contents;
}

// The framed "witty --info" block, every line kBoxInnerColumns + 4 columns wide.
std::vector<std::string> info_box_lines(const WelcomeFacts& facts) {
    std::string bar = repeated("\xE2\x94\x80", kBoxInnerColumns + 2);
    std::string side = colored(kBoxColor, "\xE2\x94\x82 ");
    std::string end = colored(kBoxColor, " \xE2\x94\x82");
    std::vector<std::string> lines = {colored(kBoxColor, "\xE2\x95\xAD" + bar + "\xE2\x95\xAE")};
    for (const std::string& content : info_contents(facts)) {
        lines.push_back(side + pad_to_columns(content, kBoxInnerColumns) + end);
    }
    lines.push_back(colored(kBoxColor, "\xE2\x95\xB0" + bar + "\xE2\x95\xAF"));
    return lines;
}

std::string prompt_line() { return colored(kPromptColor, "\xE2\x9D\xAF witty --info"); }

// Every row ends with CR LF and one blank row follows, so the cursor ends rows.size() + 1 rows down.
std::string joined_lines(const std::vector<std::string>& left_lines, const std::vector<std::string>& right_lines) {
    std::string text;
    for (size_t row = 0; row < left_lines.size(); ++row) {
        text += left_lines[row];
        if (!right_lines[row].empty()) {
            text += moved_to_column(kRightColumnStart) + right_lines[row];
        }
        text += "\r\n";
    }
    return text + "\r\n";
}

WelcomeScreen wide_screen(const WelcomeFacts& facts) {
    std::vector<std::string> title = title_art();
    std::string logo_margin = moved_to_column(kLogoColumns + kLogoGap);
    std::vector<std::string> left_lines(static_cast<size_t>(kLogoRows), "");
    for (size_t row = 0; row < title.size(); ++row) {
        left_lines[row] = logo_margin + title[row];
    }
    left_lines[kSubtitleRow] = logo_margin + colored(kTextColor, kTerminalKind);
    left_lines[kSubtitleRow + 1] = logo_margin + colored(kTextColor, "inspired by Kitty");
    for (const std::string& feature : feature_lines()) {
        left_lines.push_back(margin() + feature);
    }
    left_lines.push_back("");
    left_lines.push_back(margin() + prompt_line());
    for (const std::string& line : info_box_lines(facts)) {
        left_lines.push_back(margin() + line);
    }
    std::vector<std::string> right_lines(left_lines.size(), "");
    std::vector<std::string> invader = invader_art();
    for (size_t row = 0; row < invader.size(); ++row) {
        right_lines[row] = invader[row];
    }
    std::vector<std::string> usage = usage_lines(facts);
    for (size_t row = 0; row < usage.size(); ++row) {
        right_lines[kLogoRows + row] = usage[row];
    }
    return {joined_lines(left_lines, right_lines), kLogoRows, kRightColumnStart, static_cast<int>(left_lines.size()) + 1};
}

WelcomeScreen narrow_screen(const WelcomeFacts& facts) {
    std::vector<std::string> lines;
    bool with_art = facts.columns >= kNoArtMinimumColumns;
    if (with_art) {
        for (const std::string& row : title_art()) {
            lines.push_back(margin() + row);
        }
    } else {
        lines.push_back(colored(kHeadlineColor, std::string("Witty v") + kWittyVersion));
    }
    lines.push_back(margin() + colored(kTextColor, std::string(kTerminalKind) + " inspired by Kitty"));
    lines.push_back("");
    for (const std::string& feature : feature_lines()) {
        lines.push_back(margin() + feature);
    }
    lines.push_back("");
    lines.push_back(margin() + prompt_line());
    if (with_art) {
        for (const std::string& line : info_box_lines(facts)) {
            lines.push_back(margin() + line);
        }
    } else {
        std::vector<std::string> contents = info_contents(facts);
        for (size_t index = 1; index < contents.size(); ++index) {  // the headline is already the first line
            lines.push_back(margin() + contents[index]);
        }
    }
    lines.push_back("");
    int usage_first_row = static_cast<int>(lines.size());
    for (const std::string& line : usage_lines(facts)) {
        lines.push_back(margin() + line);
    }
    std::string text = joined_lines(lines, std::vector<std::string>(lines.size(), ""));
    return {text, usage_first_row, kTextMargin, static_cast<int>(lines.size()) + 1};
}

}  // namespace

bool welcome_has_logo_margin(int terminal_columns) { return terminal_columns >= kWideMinimumColumns; }

WelcomeScreen build_welcome_screen(const WelcomeFacts& facts) {
    return welcome_has_logo_margin(facts.columns) ? wide_screen(facts) : narrow_screen(facts);
}

std::string build_welcome_text(const WelcomeFacts& facts) { return build_welcome_screen(facts).text; }

}  // namespace witty
