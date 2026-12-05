// MODULE: render/hresult_check
// RESPONSIBILITY: Turn a failed HRESULT into an exception that names the failed step.
// DEPENDS ON: Win32
// EXPOSES: throw_if_failed
#pragma once

#include <windows.h>

#include <cstdio>
#include <stdexcept>

namespace witty {

inline void throw_if_failed(HRESULT result, const char* step) {
    if (FAILED(result)) {
        char message[96];
        std::snprintf(message, sizeof(message), "%s failed (hresult 0x%08lx)", step,
                      static_cast<unsigned long>(result));
        throw std::runtime_error(message);
    }
}

}  // namespace witty
