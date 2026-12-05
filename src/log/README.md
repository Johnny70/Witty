# src/log

**Responsibility:** Machine-readable JSON log lines (stderr, and the debugger output on Windows).

**Contents:** `log.h`, `log.cpp`, `crash_handler.h`, `crash_handler.cpp` (the text of a crash line), `crash_handler_windows.cpp` (unhandled exception filter), `crash_handler_posix.cpp` (SIGSEGV, SIGBUS, SIGFPE, SIGILL and SIGABRT on an alternate stack; logs the signal number and fault address, then ends the process with the same signal).

**Allowed dependencies:** Standard library only (`log.cpp` uses OutputDebugString on Windows builds; `crash_handler_*` use Win32 or sigaction). Every other directory may depend on `log`.
