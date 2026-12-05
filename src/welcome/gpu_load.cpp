// MODULE: welcome/gpu_load
// RESPONSIBILITY: Implementation of measure_gpu_percent.
// DEPENDS ON: welcome/gpu_load.h, log/log.h
// EXPOSES: see gpu_load.h
#include "welcome/gpu_load.h"

#include <windows.h>

#include <pdh.h>
#include <pdhmsg.h>

#include <string>
#include <vector>

#include "log/log.h"

namespace witty {

namespace {

constexpr wchar_t kCounterPath[] = L"\\GPU Engine(*engtype_3D)\\Utilization Percentage";
constexpr double kMaxPercent = 100.0;

int fail(const std::string& what, PDH_STATUS status) {
    log_error("gpu_load", what + " failed, status " + std::to_string(static_cast<unsigned long>(status)));
    return -1;
}

// Sums the counter over all matching engines. Returns -1 when the values cannot be read.
double summed_counter_value(PDH_HCOUNTER counter) {
    DWORD buffer_bytes = 0;
    DWORD item_count = 0;
    PDH_STATUS status = PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE, &buffer_bytes, &item_count, nullptr);
    if (status != PDH_MORE_DATA) {
        return -1.0;
    }
    std::vector<char> buffer(buffer_bytes);
    auto* items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buffer.data());
    status = PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE, &buffer_bytes, &item_count, items);
    if (status != ERROR_SUCCESS) {
        return -1.0;
    }
    double sum = 0.0;
    for (DWORD index = 0; index < item_count; ++index) {
        sum += items[index].FmtValue.doubleValue;
    }
    return sum;
}

}  // namespace

int measure_gpu_percent(unsigned interval_milliseconds) {
    PDH_HQUERY query = nullptr;
    PDH_STATUS status = PdhOpenQueryW(nullptr, 0, &query);
    if (status != ERROR_SUCCESS) {
        return fail("PdhOpenQuery", status);
    }
    PDH_HCOUNTER counter = nullptr;
    status = PdhAddEnglishCounterW(query, kCounterPath, 0, &counter);
    if (status != ERROR_SUCCESS) {
        PdhCloseQuery(query);
        return fail("PdhAddEnglishCounter", status);
    }
    PdhCollectQueryData(query);
    Sleep(interval_milliseconds);
    status = PdhCollectQueryData(query);
    int percent = status == ERROR_SUCCESS ? -1 : fail("PdhCollectQueryData", status);
    if (status == ERROR_SUCCESS) {
        double sum = summed_counter_value(counter);
        percent = sum < 0.0 ? fail("PdhGetFormattedCounterArray", PDH_INVALID_DATA)
                            : static_cast<int>((sum > kMaxPercent ? kMaxPercent : sum) + 0.5);
    }
    PdhCloseQuery(query);
    return percent;
}

}  // namespace witty
