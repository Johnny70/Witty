// MODULE: ctl/live_usage
// RESPONSIBILITY: Keep the CPU/RAM/GPU bars of the welcome screen updated for as long as they are on screen.
// DEPENDS ON: ctl/usage_locator.h, ctl/console_output.h, welcome/welcome_usage.h, welcome/system_stats.h
// EXPOSES: run_live_usage, launch_live_usage
#pragma once

namespace witty {

// Runs as `witty.exe --welcome-live <pid>`: attaches to the console that process `console_owner` uses (the
// shell of the pane), then about every 250 ms measures and rewrites the bars in place, while the shell keeps
// working in the same console. Ends when the bars are no longer visible (scrolled away, cleared, resized),
// when only this process is left in the console (the shell ended) or when writing fails. Returns the exit code.
int run_live_usage(unsigned long console_owner);

// Starts `<this exe> --welcome-live <another process of this console>` and returns at once. False (logged)
// when this console has no other process or the program cannot be started.
bool launch_live_usage();

}  // namespace witty
