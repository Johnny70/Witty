// MODULE: welcome/welcome_facts
// RESPONSIBILITY: The values the welcome screen shows, collected by the caller so the screen text stays pure.
// DEPENDS ON: standard library
// EXPOSES: kWittyVersion, WelcomeFacts
#pragma once

#include <cstdint>

namespace witty {

inline constexpr const char* kWittyVersion = "1.0.13";

struct WelcomeFacts {
    int columns = 80;                       // width of the terminal the text is made for
    int cpu_percent = -1;                   // 0..100, -1 = could not be measured
    std::uint64_t ram_used_megabytes = 0;
    std::uint64_t ram_total_megabytes = 0;  // 0 = could not be measured
    int gpu_percent = -1;                   // 0..100, -1 = could not be measured
    int code_lines = 0;                     // lines of C++ in the program; 0 = unknown, the line is left out
};

}  // namespace witty
