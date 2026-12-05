# tests/vt

**Responsibility:** Tests for `src/vt`, one `<module>_test.cpp` per module.

**Contents:** Test executables registered in the root `CMakeLists.txt`. `parser_graphics_test` covers how the parser collects APC (ST or BEL ended) and OSC 7777 strings, including the 8 MiB limit.

**Allowed dependencies:** `src/vt` (and what it already depends on) and `tests/check.h`.
