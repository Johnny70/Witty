# src

**Responsibility:** All application code of Witty.

**Contents:** `main.cpp` (entrypoint) and one directory per responsibility: `log`, `text`, `theme`, `vt`, `pty`, `paths`, `clipboard`, `config`, `find`, `layout`, `window`, `render`, `app`, `settings_ui`, `update`.

**Allowed dependencies:** `main.cpp` depends only on `app` and `settings_ui` (the settings window, `--settings`). `settings_ui` -> `config`, `theme`, `text`, `log`. `update` -> `log` and Windows only; `config` uses its address check. See each directory's README. Direction: `app` -> `window`, `render`, `config`, `find`, `layout`, `clipboard`, `pty`, `vt` -> `text` -> `log`. `vt` depends on `theme` and the standard library only.
