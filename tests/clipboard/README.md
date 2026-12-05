# tests/clipboard

**Responsibility:** Tests for `src/clipboard`.

**Contents:** `clipboard_text_test` (pure), `clipboard_test` (uses the real system clipboard; it restores the previous text afterwards, but non-text clipboard content is replaced).

**Allowed dependencies:** `src/clipboard`, `src/window` and `tests/check.h`.
