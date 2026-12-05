# src/pty

**Responsibility:** Run a shell attached to a Windows pseudo console (ConPTY) and move bytes in and out.

**Contents:** `pty.h` (platform-independent Pty interface, `create_pty`), `conpty.*` (Windows ConPty), `pty_factory_windows.cpp` (create_pty for Windows), `shell_locator.*` (whitelisted shell paths; PowerShell starts with a prompt wrapper that reports the folder with OSC 7), `posix_pty.*` (Linux forkpty Pty, SIGHUP then SIGKILL on close), `pty_factory_posix.cpp`, `shell_locator_posix.cpp` ($SHELL else /bin/sh), `command_line_split.*` (portable command line splitting), `byte_queue.h` (thread-safe buffer), `pty_reader.*` (reader thread).

**Allowed dependencies:** Win32, standard library, `log`.

**Security:** the shell is only taken from fixed install paths under `%ProgramFiles%` and `%SystemRoot%`; PATH and the current directory are never searched.
