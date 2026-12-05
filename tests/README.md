# tests

**Responsibility:** Automated tests. The layout mirrors `src/` exactly: `tests/<dir>/<module>_test.cpp` tests `src/<dir>/<module>`.

**Contents:** `check.h` (the `CHECK` macro) and one directory per `src` directory. Each test file is its own executable and returns 0 on success; all are registered in `CMakeLists.txt`.

**Allowed dependencies:** The module under test and `check.h`.

**Notes:** `pty/conpty_test` runs a real `cmd.exe /c echo` through ConPTY and `app/workspace_test` and `app/scene_builder_test` (real `cmd.exe` sessions), `window/window_test`, `render/d3d_renderer_test` and `clipboard/clipboard_test` create hidden windows; all are local and deterministic. `app/application*.cpp` has no test because it needs an interactive session; its parts are tested individually.

- `vt/graphics/`: Kitty graphics protocol tests (own README)
- `ctl/`, `session/`: icat encoder and session file tests (own READMEs)
- `remote/`: remote control tests (own README); `app/remote_executor_test` runs requests against real `cmd.exe` sessions
