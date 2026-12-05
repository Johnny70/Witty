// MODULE: remote/remote_arguments
// RESPONSIBILITY: Read the value of one `name=value` argument of a remote control request.
// DEPENDS ON: remote/remote_request.h
// EXPOSES: ArgumentBit, read_argument
#pragma once

#include <string>

#include "remote/remote_request.h"

namespace witty {

// One bit per argument name, used to say which arguments a command accepts or requires.
namespace ArgumentBit {
constexpr unsigned kPane = 1;
constexpr unsigned kIndex = 2;
constexpr unsigned kText = 4;
constexpr unsigned kKeys = 8;
constexpr unsigned kExtent = 16;
constexpr unsigned kAxis = 32;
constexpr unsigned kAmount = 64;
constexpr unsigned kWhere = 128;
constexpr unsigned kCwd = 256;
}  // namespace ArgumentBit

// Reads `token` (`name=value`, or `text=...`/`keys=...` with the rest of the line) into `request`.
// Returns the ArgumentBit of the argument, or 0 and fills `error` when the name is unknown or the value is bad.
unsigned read_argument(const std::string& token, RemoteRequest& request, std::string& error);

// True for the arguments that take the rest of the line (text= and keys=).
bool takes_rest_of_line(const std::string& token);

}  // namespace witty
