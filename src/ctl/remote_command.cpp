// MODULE: ctl/remote_command
// RESPONSIBILITY: Implementation of run_remote_command.
// DEPENDS ON: ctl/remote_command.h, remote/remote_client.h
// EXPOSES: see remote_command.h
#include "ctl/remote_command.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "remote/remote_client.h"

namespace witty {

int run_remote_command(int argument_count, char** arguments) {
    int first_word = 0;
    unsigned long process_id = 0;
    if (argument_count > 1 && std::string(arguments[0]) == "--pid") {
        process_id = std::strtoul(arguments[1], nullptr, 10);
        first_word = 2;
    }
    if (first_word >= argument_count) {
        std::fprintf(stderr, "usage: wittyctl [--pid N] <command> [pane=N] [index=N] [text=...]\n");
        return 2;
    }
    if (process_id == 0) {
        std::vector<unsigned long> running = find_running_witty_processes();
        if (running.size() != 1) {
            std::fprintf(stderr, "wittyctl: found %zu running Witty windows, use --pid N\n", running.size());
            return 2;
        }
        process_id = running[0];
    }
    std::string request_line;
    for (int index = first_word; index < argument_count; ++index) {
        request_line += index == first_word ? "" : " ";
        request_line += arguments[index];
    }
    std::string reply;
    std::string error;
    if (!send_remote_request(process_id, request_line, reply, error)) {
        std::fprintf(stderr, "wittyctl: %s\n", error.c_str());
        return 1;
    }
    std::fputs(reply.c_str(), stdout);
    return reply.compare(0, 10, "{\"ok\":true") == 0 ? 0 : 1;
}

}  // namespace witty
