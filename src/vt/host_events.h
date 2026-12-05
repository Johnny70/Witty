// MODULE: vt/host_events
// RESPONSIBILITY: What a program tells the host through escape sequences: title, directory, bell, clipboard write.
// DEPENDS ON: standard library
// EXPOSES: HostEvents, size limits
#pragma once

#include <cstddef>
#include <optional>
#include <string>

namespace witty {

constexpr size_t kMaxTitleBytes = 256;
constexpr size_t kMaxWorkingDirectoryBytes = 4096;
constexpr size_t kMaxClipboardWriteBytes = 1024u * 1024u;

// Written by the parser (osc_handler, BEL), read and drained by the host. The vt layer never logs.
struct HostEvents {
    std::string title;              // OSC 0/2, UTF-8 without control characters, empty when never set
    std::string working_directory;  // OSC 7, the percent-decoded path of the file:// URI
    int bell_count = 0;             // number of BEL characters received, only ever increases
    // OSC 52 write request, UTF-8. Only the newest request is kept; the host clears it when done.
    std::optional<std::string> clipboard_write;
};

}  // namespace witty
