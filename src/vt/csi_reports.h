// MODULE: vt/csi_reports
// RESPONSIBILITY: Answer the CSI queries a program sends to learn about the terminal.
// DEPENDS ON: vt/screen.h, vt/csi_sequence.h
// EXPOSES: dispatch_report, kTerminalVersionName
#pragma once

#include "vt/csi_sequence.h"
#include "vt/screen.h"

namespace witty {

// Name and version sent in reply to XTVERSION (CSI > q).
constexpr const char* kTerminalVersionName = "Witty 0.1";

// Answers: DSR 5 (status), DSR 6 (cursor position), DSR ?6 (cursor position with page),
// DSR ?15 (printer: none), DA1 (CSI c), DA2 (CSI > c) and XTVERSION (CSI > q).
// Returns true when `sequence` was one of these queries (even if its parameter got no answer).
bool dispatch_report(const Screen& screen, const CsiSequence& sequence, const ReplySink& reply);

}  // namespace witty
