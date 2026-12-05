// MODULE: tests/app/pump_workspace
// RESPONSIBILITY: Let a test workspace answer the terminal queries a fresh shell sends.
// DEPENDS ON: app/workspace.h
// EXPOSES: pump_workspace
#pragma once

#include <windows.h>

#include "app/workspace.h"

// The console host asks for the cursor position at startup and waits for the answer; without
// it closing the console can block. The real application answers from its wake handler.
inline void pump_workspace(witty::Workspace& workspace) {
    constexpr DWORD kPumpMilliseconds = 500;
    DWORD start = GetTickCount();
    while (GetTickCount() - start < kPumpMilliseconds) {
        workspace.process_output();
        Sleep(10);
    }
}
