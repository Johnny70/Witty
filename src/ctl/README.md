# src/ctl

**Responsibility:** `wittyctl.exe`, the command line client for the remote control pipe.

**Contents:** `wittyctl.cpp` (finds the single running Witty window or uses `--pid N`, sends one request line, prints the JSON reply; exit code 0 when `ok` is true).

`icat_encoder.*` (PNG header size and the OSC 7777 text for `wittyctl icat <file.png>`, which writes to the terminal it runs in and needs no pipe).

`wittyctl welcome` prints the welcome screen into the terminal it runs in (also needs no pipe): `welcome_screen.*` (the logo image first, a short pause, then the text), `console_output.*` (console width, VT mode, UTF-16 output), `logo_resource.*` (the PNG embedded by `src/resources/wittyctl.rc`), `live_usage.*` (`witty.exe --welcome-live <pid>`: a small background process that attaches to the pane console and rewrites the CPU/RAM/GPU bars every ~250 ms for as long as they are visible; it ends when they scroll away or are cleared, or when the shell has ended) and `usage_locator.*` (finds the three bar rows in the visible console by their CPU/RAM/GPU labels).

**Allowed dependencies:** `welcome/`, `remote/pipe_server.h` (pipe name only), Win32.

**Shared and Linux:** `remote_command.*` is the remote-control part of wittyctl (portable); `wittyctl_posix.cpp` is the Linux main (with `icat` and `welcome`); `welcome_screen_posix.cpp`, `live_usage_posix.cpp` (the bars are rewritten by a background process that reads the pane over the socket, so it needs `WITTY_PID` from the pane) and `logo_resource_posix.cpp` are the Linux side of the welcome screen.
