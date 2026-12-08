// MODULE: ctl/wittyctl_posix
// RESPONSIBILITY: Linux command line client for the Witty remote control socket, and `icat` / `welcome` for the terminal it runs in.
// DEPENDS ON: ctl/remote_command.h, ctl/icat_encoder.h, ctl/welcome_screen.h
// EXPOSES: main
// USAGE: wittyctl icat <file.png>   shows the image in the terminal it runs in (no socket needed)
//        wittyctl welcome           prints the welcome screen in the terminal it runs in (no socket needed)
//        wittyctl [--pid N] <command> [name=value ...] (see src/remote/README.md)
#include <sys/ioctl.h>
#include <unistd.h>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "ctl/icat_encoder.h"
#include "ctl/remote_command.h"
#include "ctl/welcome_screen.h"

namespace {

constexpr std::streamoff kMaxIcatFileBytes = 32LL * 1024 * 1024;
constexpr unsigned kPixelsPerColumn = 8;  // an image is shown at about its pixel size, but never wider than the window

int terminal_columns() {
    winsize size = {};
    return ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0 ? size.ws_col : 80;
}

// wittyctl icat <file.png>: shows the image in the terminal this program runs in.
int show_image(const char* path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    std::streamoff size = file ? static_cast<std::streamoff>(file.tellg()) : 0;
    if (size <= 0 || size > kMaxIcatFileBytes) {
        std::fprintf(stderr, "wittyctl: cannot read %s (missing, empty or over %d MiB)\n", path,
                     static_cast<int>(kMaxIcatFileBytes / (1024 * 1024)));
        return 1;
    }
    file.seekg(0);
    std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    witty::PngSize png_size;
    if (!witty::read_png_size(bytes, png_size)) {
        std::fprintf(stderr, "wittyctl: %s is not a readable PNG file\n", path);
        return 1;
    }
    int columns = static_cast<int>((png_size.width + kPixelsPerColumn - 1) / kPixelsPerColumn);
    columns = columns > terminal_columns() ? terminal_columns() : columns;
    std::string output = witty::encode_icat(bytes, columns < 1 ? 1 : columns);
    if (write(STDOUT_FILENO, output.data(), output.size()) != static_cast<ssize_t>(output.size())) {
        std::fprintf(stderr, "wittyctl: writing to the terminal failed\n");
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
