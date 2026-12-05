# packaging

**Responsibility:** Turn a Release build into something a user can install without a compiler.

**Contents:**
- `make-portable-zip.ps1`: builds Release and writes `dist\Witty-portable.zip` (witty.exe, wittyctl.exe, README.md and the two scripts below).
- `install.ps1`: copies the files to `%LOCALAPPDATA%\Programs\Witty` and adds a Start menu shortcut. With `-OpenHereMenu` it also adds "Open Witty here" to the folder right-click menu (HKCU only, runs `witty.exe --cwd "<folder>"`). No admin rights are needed.
- `uninstall.ps1`: removes all of the above and keeps `%APPDATA%\Witty` (settings and session).

- `install.sh` / `uninstall.sh` / `witty.desktop` (Linux): per-user install of `witty`, desktop entry and icon under `~/.local`, packed into the tarball by `tools/make_release_linux.sh`.

**Allowed dependencies:** cmake and PowerShell. Nothing here is used by the program at run time.

**Not done:** an MSI/MSIX installer, registering Witty as the Windows default terminal (needs COM delegation) and code signing. Run the scripts with `powershell -ExecutionPolicy Bypass -File install.ps1` when scripts are blocked.
