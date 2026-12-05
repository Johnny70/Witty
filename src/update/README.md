# src/update

**Responsibility:** Self-update: look for a newer witty, download it as a zip, verify it, unpack witty.exe and swap it in.

**Contents:** `https_url.*` (only plain https addresses), `version_compare.*` (`major.minor.patch`), `update_manifest.*` (reads `version.json`: `{"version":"1.0.1","url":"https://same-host/witty.zip","sha256":"<64 lower case hex of the zip>"}`; the download must be on the manifest's host), `sha256.*` (Windows CNG), `http_client.*` (one WinHTTP GET with time and size limits), `update_steps.*` (check and verified download with the fetch function passed in, so tests need no network), `zip_reader.*` (takes exactly one entry, `witty.exe`, out of the zip in memory: stored or deflated only, size limit, CRC-32 checked; uses `vt/graphics/inflate_raw` for deflate), `executable_swap.*` (writes `witty.exe.new`, renames the running exe to `witty.exe.old`, moves the new one in; the `.old` file is deleted at the next start) and `update_worker.*` (detached background threads that queue events for the UI thread).

**Flow:** `check_for_updates` (default true) and `update_url` (default https://ladana.se/witty/version.json) in witty.conf -> check at start -> newer version -> Yes/No question -> download of witty.zip, SHA-256 check of the zip, unpack, swap -> Witty restarts (after saving the session) with the new exe. Failures of the check are only logged; a failed install is shown to the user and the old exe stays in place.

**Allowed dependencies:** `log`, Windows (winhttp, bcrypt). Nothing else in `src`.

**Linux (phase 5):** `http_client_posix.cpp` is libcurl (https only, no redirects, time and size limits, status 200 only). `executable_swap_posix.cpp` refuses anything that is not an ELF file, writes `witty.new`, renames the running program to `witty.old` (same inode, so it keeps working) and renames the new one in; the `.old` file is deleted at the next start. `update_platform.h` names the entry in the zip (`witty` / `witty.exe`) and the manifest (`version-linux.json` / `version.json`); on Linux `update_url` defaults to https://ladana.se/witty/version-linux.json. The Linux zip is `witty-linux.zip` from `tools/make_release_linux.sh`.
