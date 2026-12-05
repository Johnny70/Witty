# tools

**Responsibility:** Scripts run by hand to produce files that are checked in. Nothing here is part of the build.

**Contents:** `make_cat_logo.py` (draws the pixel-art cat of the welcome screen into `img/witty-cat.png`; run `python tools/make_cat_logo.py` from the project root, needs Pillow).

`make_release.ps1` (run it without arguments: builds Release, takes the version from `kWittyVersion`, packs `build\Release\witty.exe` into `build\upload\witty.zip`, writes `build\upload\version.json` (address `https://github.com/Johnny70/Witty/releases/download/v<version>/witty.zip`, SHA-256 of the zip) and opens the folder; attach those two files to a GitHub release tagged `v<version>` (`-DownloadUrl` overrides the address). `-SkipBuild` and `-DoNotOpen` switch the build and the folder window off).

`make_release_linux.sh` (Linux: builds Release in `build-linux-release`, writes `witty-linux.zip` (one entry, `witty`), `version-linux.json` (address `https://github.com/Johnny70/Witty/releases/download/v<version>/witty-linux.zip`, SHA-256 of the zip; `DOWNLOAD_URL` overrides it) and a first-install tarball with desktop file, icon and install scripts; attach zip and json to the same GitHub release as the Windows files).

**Allowed dependencies:** Python with Pillow for the logo (writes only to `img/`); PowerShell for the manifest (writes only the folder given).
