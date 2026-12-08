// MODULE: ctl/welcome_screen_posix
// RESPONSIBILITY: run_welcome_screen for Linux: measure the computer, send the logo image and print the welcome screen to stdout (the live bars as a background process).
// DEPENDS ON: ctl/welcome_screen.h, ctl/icat_encoder.h, ctl/logo_resource.h, welcome/system_stats.h, welcome/welcome_text.h
// EXPOSES: see welcome_screen.h
#include "ctl/welcome_screen.h"

#include <sys/ioctl.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

#include "ctl/icat_encoder.h"
#include "ctl/live_usage.h"
#include "ctl/logo_resource.h"
#include "welcome/system_stats.h"
#include "welcome/welcome_text.h"

namespace witty {

namespace {

constexpr int kImageArrivalMilliseconds = 150;
constexpr int kDefaultColumns = 80;

int terminal_columns() {
    winsize size = {};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0) {
        return size.ws_col;
    }
    return kDefaultColumns;
}

bool write_all(const std::string& text) {
    return std::fwrite(text.data(), 1, text.size(), stdout) == text.size() && std::fflush(stdout) == 0;
}

}  // namespace

int run_welcome_screen(bool keep_bars_live) {
    WelcomeFacts facts;
    facts.columns = terminal_columns();
    facts.code_lines = WITTY_CODE_LINES;
    read_system_facts(facts);
    if (welcome_has_logo_margin(facts.columns)) {
        std::string png;
        std::string chunks = load_logo_png(png) ? encode_image_chunks(png, kLogoColumns) : "";
        if (!chunks.empty()) {
            if (!write_all(chunks)) {
                return 1;
            }
            // The terminal forwards graphics commands at once while text is delivered in batches.
            std::this_thread::sleep_for(std::chrono::milliseconds(kImageArrivalMilliseconds));
        }
    }
    if (!write_all(build_welcome_screen(facts).text)) {
        return 1;
    }
    if (keep_bars_live && isatty(STDOUT_FILENO) && !launch_live_usage()) {
        std::fprintf(stderr, "witty: the usage bars stay as they are, see the log\n");
    }
    return 0;
}

}  // namespace witty
