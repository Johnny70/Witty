// MODULE: ctl/remote_command
// RESPONSIBILITY: The remote-control part of wittyctl: parse "[--pid N] <command> ...", send it, print the reply.
// DEPENDS ON: remote/remote_client.h
// EXPOSES: run_remote_command
#pragma once

namespace witty {

// `arguments` are the command line words after the program name. Prints the JSON reply to stdout and
// errors to stderr. Returns 0 when the reply says ok, 1 when it does not or the request failed,
// 2 for a usage error or when the window to talk to cannot be chosen.
int run_remote_command(int argument_count, char** arguments);

}  // namespace witty
