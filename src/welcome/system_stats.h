// MODULE: welcome/system_stats
// RESPONSIBILITY: Measure CPU load, memory use and GPU load of this computer for the welcome screen.
// DEPENDS ON: Win32, welcome/gpu_load.h, welcome/cpu_percent.h, welcome/welcome_facts.h, log/log.h
// EXPOSES: read_system_facts
#pragma once

#include "welcome/welcome_facts.h"

namespace witty {

// Fills `facts` with the measured values; `facts.columns` is left as it was. Takes about 250 ms because
// CPU and GPU load are rates. A value that cannot be measured keeps its "unknown" default and is logged.
void read_system_facts(WelcomeFacts& facts);

}  // namespace witty
