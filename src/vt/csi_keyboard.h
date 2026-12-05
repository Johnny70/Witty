// MODULE: vt/csi_keyboard
// RESPONSIBILITY: The Kitty keyboard protocol sequences: push, pop, set and query the flags.
// DEPENDS ON: vt/screen.h, vt/csi_sequence.h
// EXPOSES: dispatch_keyboard_protocol
#pragma once

#include "vt/csi_sequence.h"
#include "vt/screen.h"

namespace witty {

// Handles CSI > flags u (push), CSI < n u (pop), CSI = flags ; mode u (set) and CSI ? u (query,
// answered with CSI ? flags u). Returns false when `sequence` is something else.
bool dispatch_keyboard_protocol(Screen& screen, const CsiSequence& sequence, const ReplySink& reply);

}  // namespace witty
