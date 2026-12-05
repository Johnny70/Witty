// MODULE: vt/csi_sequence
// RESPONSIBILITY: Data for one parsed CSI escape sequence and parameter helpers.
// DEPENDS ON: standard library
// EXPOSES: CsiSequence, ReplySink, param_or, count_param
#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace witty {

// Receives bytes the terminal must send back to the application (e.g. cursor reports).
using ReplySink = std::function<void(const std::string&)>;

struct CsiSequence {
    std::vector<int> params;       // -1 marks an omitted parameter
    std::vector<bool> after_colon; // after_colon[i]: params[i] was joined to params[i-1] by ':'
    char private_marker = 0;       // '?', '<', '=', '>' or 0
    char intermediate = 0;         // last byte 0x20-0x2F before the final byte, or 0
    char final_byte = 0;
};

// Returns the parameter at `index`, or `default_value` when missing or omitted.
inline int param_or(const CsiSequence& sequence, std::size_t index, int default_value) {
    if (index >= sequence.params.size() || sequence.params[index] < 0) {
        return default_value;
    }
    return sequence.params[index];
}

// Like param_or with default 1, and 0 is also treated as 1 (standard count semantics).
inline int count_param(const CsiSequence& sequence, std::size_t index) {
    int value = param_or(sequence, index, 1);
    return value == 0 ? 1 : value;
}

}  // namespace witty
