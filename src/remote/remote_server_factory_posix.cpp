// MODULE: remote/remote_server_factory_posix
// RESPONSIBILITY: Create the Unix socket server and name its endpoint.
// DEPENDS ON: remote/remote_server.h, remote/unix_socket_server.h, remote/socket_paths.h
// EXPOSES: create_remote_server, remote_endpoint_name
#include "remote/remote_server.h"
#include "remote/socket_paths.h"
#include "remote/unix_socket_server.h"

namespace witty {

std::unique_ptr<RemoteServer> create_remote_server() { return std::make_unique<UnixSocketServer>(); }

std::string remote_endpoint_name(unsigned long process_id) { return remote_socket_path(process_id).string(); }

}  // namespace witty
