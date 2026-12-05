# packaging

**Responsibility:** Turn a Release build into something a user can install without a compiler.

**Contents:**
- `witty.iss` and `make-installer.ps1` (the installer): `make-installer.ps1` builds Release, reads the version from `kWittyVersion` and compiles `witty.iss` with Inno Setup 6 into `dist\Witty-Setup-<version>.exe` (`-SkipBuild` reuses `build\Release`). The installer needs no admin rights, installs to `%LOCALAPPDATA%\Programs\Witty` (where the self-updater can replace `witty.exe`), adds a Start menu entry and an uninstall entry in Windows Settings, and offers three checkboxes: desktop shortcut (off), "Open Witty here" folder menu (on) and `wittyctl` in the user PATH (on). Uninstall removes all of it and keeps `%APPDATA%\Witty`. Checked by a silent install into a temp folder and a silent uninstall (files, PATH, folder menu and Start menu all back as before).
- `make-portable-zip.ps1`: builds Release and writes `dist\Witty-portable.zip` (witty.exe, wittyctl.exe, README.md and the two scripts below).
- `install.ps1`: copies the files to `%LOCALAPPDATA%\Programs\Witty` and adds a Start menu shortcut. With `-OpenHereMenu` it also adds "Open Witty here" to the folder right-click menu (HKCU only, runs `witty.exe --cwd "<folder>"`). No admin rights are needed.
- `uninstall.ps1`: removes all of the above and keeps `%APPDATA%\Witty` (settings and session).

- `install.sh` / `uninstall.sh` / `witty.desktop` (Linux): per-user install of `witty`, desktop entry and icon under `~/.local`, packed into the tarball by `tools/make_release_linux.sh`.

**Allowed dependencies:** cmake, PowerShell and Inno Setup 6 (for the installer). Nothing here is used by the program at run time.

**Not done:** an MSI/MSIX installer, an installer test in CI (Inno Setup runs only on a developer machine), registering Witty as the Windows default terminal (needs COM delegation) and code signing. Run the scripts with `powershell -ExecutionPolicy Bypass -File install.ps1` when scripts are blocked.
