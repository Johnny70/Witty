// MODULE: welcome/gpu_load
// RESPONSIBILITY: Measure how busy the 3D engines of the GPUs are, from the Windows performance counters (Linux: amdgpu sysfs or nvidia-smi, see gpu_load_posix.cpp; the interval is not used there).
// DEPENDS ON: Win32 (pdh), log/log.h
// EXPOSES: measure_gpu_percent
#pragma once

namespace witty {

// Samples the counter "GPU Engine(*engtype_3D)\Utilization Percentage" twice, `interval_milliseconds`
// apart, and returns the summed load capped at 100. Returns -1 (and logs why) when the counter does
// not exist, for example without a WDDM 2.0 driver.
int measure_gpu_percent(unsigned interval_milliseconds);

}  // namespace witty
