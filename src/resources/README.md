# src/resources

**Responsibility:** Windows resources linked into `witty.exe` (not into the libraries or tests).

**Contents:** `resource_ids.h` (the numeric ids, shared by the .rc files and the code), `witty.rc` (the application icon from `img/witty.ico` and the logo `img/witty-cat.png` for the welcome screen, linked into `witty.exe`), `wittyctl.rc` (the same cat as RCDATA, linked into `wittyctl.exe` for `wittyctl welcome`).

**Allowed dependencies:** `img/` only. The code loads the icon through `window/app_icon.h`.
