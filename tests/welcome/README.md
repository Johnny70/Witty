# tests/welcome

**Responsibility:** Tests for `src/welcome`.

**Contents:** `terminal_text_test.cpp`, `pixel_art_test.cpp`, `stat_bars_test.cpp`, `welcome_text_test.cpp` (the text is fed through the VT parser and checked for the free logo margin, content and width variants), `system_stats_test.cpp` (CPU percent maths and sane measured values), `welcome_policy_test.cpp` (policy table and the marker file in a temporary folder), `welcome_usage_test.cpp` (the bar lines and that the refresh text redraws the bars in place in both layouts).

`gpu_load` has no test of its own: its value depends on the machine and is only checked for range in `system_stats_test`.

**Allowed dependencies:** `welcome/`, `vt/`, `check.h`.
