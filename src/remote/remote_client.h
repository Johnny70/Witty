// MODULE: remote/remote_client
// RESPONSIBILITY: The client side of the remote control protocol: find running Witty windows and send one request.
// DEPENDS ON: standard library
// EXPOSES: send_remote_request, find_running_witty_processes
#pragma once

#include <string>
#include <vector>

namespace witty {

// Sends `request_line` (without line end) to the Witty window of `process_id` and stores its one reply line in `reply`.
// Returns false and fills `error` when the window cannot be reached or does not answer.
bool send_remote_request(unsigned long process_id, const std::string& request_line, std::string& reply,
                         std::string& error);

// Process ids of all running Witty windows.
std::vector<unsigned long> find_running_witty_processes();

}  // namespace witty
