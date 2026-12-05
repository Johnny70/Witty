# src/clipboard

**Responsibility:** Read and write Unicode text on the Windows clipboard.

**Contents:** `clipboard_text.*` (pure conversion between terminal text and clipboard text: UTF-8 `\n` vs UTF-16 CRLF), `clipboard.*` (Win32 clipboard access with retry).

**Allowed dependencies:** Win32, `text`, `log`.

**Linux:** `clipboard_posix.cpp` keeps the text in memory (copy and paste inside Witty work; sharing with other programs arrives with the SDL window).
