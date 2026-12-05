// MODULE: ctl/wittyctl
// RESPONSIBILITY: Command line client for the Witty remote control pipe.
// DEPENDS ON: Win32, ctl/remote_command.h, ctl/icat_encoder.h, ctl/console_output.h, ctl/welcome_screen.h
// EXPOSES: main
// USAGE: wittyctl icat <file.png>   shows the image in the terminal it runs in (no pipe needed)
//        wittyctl welcome           prints the welcome screen in the terminal it runs in (no pipe needed)
//        wittyctl [--pid N] <command> [name=value ...] (see src/remote/README.md)
//        Prints the JSON reply. Exit code 0 when the reply says ok, 1 otherwise.
#include <windows.h>

#include <cstdio>
#include <string>

#include "ctl/console_output.h"
#include "ctl/icat_encoder.h"
#include "ctl/welcome_screen.h"
#include "ctl/remote_command.h"

namespace {

constexpr long long kMaxIcatFileBytes = 32LL * 1024 * 1024;
constexpr unsigned kPixelsPerColumn = 8;  // an image is shown at about its pixel size, but never wider than the window

// wittyctl icat <file.png>: shows the image in the terminal this program runs in.
int show_image(const char* path) {
    std::string bytes;
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    LARGE_INTEGER size = {};
    if (file == INVALID_HANDLE_VALUE || GetFileSizeEx(file, &size) == 0 || size.QuadPart <= 0 ||
        size.QuadPart > kMaxIcatFileBytes) {
        std::fprintf(stderr, "wittyctl: cannot read %s (missing, empty or over %d MiB)\n", path,
                     static_cast<int>(kMaxIcatFileBytes / (1024 * 1024)));
        if (file != INVALID_HANDLE_VALUE) {
            CloseHandle(file);
        }
        return 1;
    }
    bytes.resize(static_cast<size_t>(size.QuadPart));
    DWORD read = 0;
    bool read_ok = ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) != 0 && read == bytes.size();
    CloseHandle(file);
    witty::PngSize png_size;
    if (!read_ok || !witty::read_png_size(bytes, png_size)) {
        std::fprintf(stderr, "wittyctl: %s is not a readable PNG file\n", path);
        return 1;
    }
    int columns = static_cast<int>((png_size.width + kPixelsPerColumn - 1) / kPixelsPerColumn);
    int available = witty::console_columns();
    columns = columns > available ? available : columns;
    std::string output = witty::encode_icat(bytes, columns < 1 ? 1 : columns);
    DWORD written = 0;
    if (WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), output.data(), static_cast<DWORD>(output.size()), &written, nullptr) == 0) {
        std::fprintf(stderr, "wittyctl: writing to the terminal failed (error %lu)\n", GetLastError());
        return 1;
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "icat") {
        return show_image(argv[2]);
    }
    if (argc == 2 && std::string(argv[1]) == "welcome") {
        return witty::run_welcome_screen(false);
    }
    return witty::run_remote_command(argc - 1, argv + 1);
}
