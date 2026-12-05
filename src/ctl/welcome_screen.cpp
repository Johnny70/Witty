// MODULE: ctl/welcome_screen
// RESPONSIBILITY: Implementation of run_welcome_screen.
// DEPENDS ON: ctl/welcome_screen.h, ctl/live_usage.h, welcome/welcome_text.h; WITTY_CODE_LINES comes from CMake
// EXPOSES: see welcome_screen.h
#include "ctl/welcome_screen.h"

#include <windows.h>

#include <cstdio>
#include <string>

#include "ctl/console_output.h"
#include "ctl/icat_encoder.h"
#include "ctl/live_usage.h"
#include "ctl/logo_resource.h"
#include "welcome/system_stats.h"
#include "welcome/welcome_text.h"

namespace witty {

namespace {

constexpr DWORD kImageArrivalMilliseconds = 150;

// The logo image as graphics chunks; "" when the screen is too narrow for it or the logo is missing.
std::string logo_chunks(int columns) {
    if (!welcome_has_logo_margin(columns)) {
        return "";
    }
    std::string png;
    if (!load_logo_png(png)) {
        std::fprintf(stderr, "wittyctl: the logo is not part of this build, showing the text only\n");
        return "";
    }
    std::string chunks = encode_image_chunks(png, kLogoColumns);
    if (chunks.empty()) {
        std::fprintf(stderr, "wittyctl: the logo is not a readable PNG, showing the text only\n");
    }
    return chunks;
}

}  // namespace

int run_welcome_screen(bool keep_bars_live) {
    WelcomeFacts facts;
    facts.columns = console_columns();
    facts.code_lines = WITTY_CODE_LINES;
    read_system_facts(facts);
    ConsoleOutput output;
    std::string chunks = logo_chunks(facts.columns);
    if (!chunks.empty()) {
        if (!output.write(chunks)) {
            return 1;
        }
        Sleep(kImageArrivalMilliseconds);
    }
    if (!output.write(build_welcome_screen(facts).text)) {
        return 1;
    }
    if (keep_bars_live && output.is_console() && !launch_live_usage()) {
        std::fprintf(stderr, "witty: the usage bars stay as they are, see the log\n");
    }
    return 0;
}

}  // namespace witty
