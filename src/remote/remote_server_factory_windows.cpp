// MODULE: remote/remote_server_factory_windows
// RESPONSIBILITY: Create the Windows pipe server and name its endpoint.
// DEPENDS ON: remote/remote_server.h, remote/pipe_server.h, text/text_encoding.h
// EXPOSES: create_remote_server, remote_endpoint_name
#include "remote/pipe_server.h"
#include "remote/remote_server.h"
#include "text/text_encoding.h"

namespace witty {

std::unique_ptr<RemoteServer> create_remote_server() { return std::make_unique<PipeServer>(); }

std::string remote_endpoint_name(unsigned long process_id) { return utf8_from_utf16(remote_pipe_name(process_id)); }

}  // namespace witty
