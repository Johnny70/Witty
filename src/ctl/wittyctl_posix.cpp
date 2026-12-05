// MODULE: ctl/wittyctl_posix
// RESPONSIBILITY: Linux command line client for the Witty remote control socket.
// DEPENDS ON: ctl/remote_command.h
// EXPOSES: main
// USAGE: wittyctl [--pid N] <command> [name=value ...] (see src/remote/README.md)
//        `icat` and `welcome` are not available on Linux yet.
#include <cstdio>
#include <string>

#include "ctl/remote_command.h"

int main(int argc, char** argv) {
    if (argc >= 2 && (std::string(argv[1]) == "icat" || std::string(argv[1]) == "welcome")) {
        std::fprintf(stderr, "wittyctl: %s is not available on Linux yet\n", argv[1]);
        return 2;
    }
    return witty::run_remote_command(argc - 1, argv + 1);
}
