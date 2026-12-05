// MODULE: vt/csi_dispatch
// RESPONSIBILITY: Execute one complete CSI sequence against a Screen.
// DEPENDS ON: vt/screen.h, vt/csi_sequence.h, vt/sgr.h
// EXPOSES: dispatch_csi
#pragma once

#include "vt/csi_sequence.h"
#include "vt/screen.h"

namespace witty {

// Handles cursor movement (A B C D E F G H d f), erase (J K X), insert/delete (@ P L M),
// scroll (S T r), SGR (m), cursor save/restore (s u), tab stops (I Z g), REP (b), DECSCUSR (SP q),
// the queries of csi_reports.h and the private modes listed in src/vt/README.md.
// Anything else is ignored.
void dispatch_csi(Screen& screen, const CsiSequence& sequence, const ReplySink& reply);

}  // namespace witty
