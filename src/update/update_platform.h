// MODULE: update/update_platform
// RESPONSIBILITY: The names that differ between platforms in the update files: the program inside the zip and the manifest.
// DEPENDS ON: standard library only
// EXPOSES: kProgramEntryName, kManifestFileName
#pragma once

namespace witty {

#ifdef _WIN32
// The one file inside witty.zip that is installed.
inline constexpr const char* kProgramEntryName = "witty.exe";
inline constexpr const char* kManifestFileName = "version.json";
#else
// The one file inside witty-linux.zip that is installed.
inline constexpr const char* kProgramEntryName = "witty";
inline constexpr const char* kManifestFileName = "version-linux.json";
#endif

}  // namespace witty
