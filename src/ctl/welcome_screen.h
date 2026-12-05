// MODULE: ctl/welcome_screen
// RESPONSIBILITY: `witty --welcome` / `wittyctl welcome`: measure the computer, draw the logo image and print the welcome screen.
// DEPENDS ON: ctl/console_output.h, ctl/icat_encoder.h, ctl/live_usage.h, ctl/logo_resource.h, welcome/system_stats.h, welcome/welcome_text.h
// EXPOSES: run_welcome_screen
#pragma once

namespace witty {

// Prints the welcome screen to the console this program runs in (no pipe needed). The logo image is
// sent first and given a moment to arrive, because the terminal forwards graphics commands at once
// while text is delivered in batches. Returns the process exit code: 0 also when the logo is missing
// (the text is still printed, a note goes to stderr), 1 when printing failed.
// `keep_bars_live`: after printing, start `witty.exe --welcome-live` (see ctl/live_usage.h) so the CPU, RAM
// and GPU bars keep changing while they are on screen. Only witty.exe can do that; wittyctl passes false.
int run_welcome_screen(bool keep_bars_live);

}  // namespace witty
