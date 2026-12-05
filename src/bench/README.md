# src/bench

**Responsibility:** Measurements of the terminal core that are not tests (they depend on the clock).

**Contents:** `witty_bench.cpp` (feeds megabytes of text through the parser and screen and prints MB/s; run `witty_bench 100`).

**Allowed dependencies:** `vt` and the standard library.
