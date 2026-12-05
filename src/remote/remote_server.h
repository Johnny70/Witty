// MODULE: remote/remote_server
// RESPONSIBILITY: The platform-independent server of the remote control protocol (one request line, one reply line).
// DEPENDS ON: remote/request_mailbox.h
// EXPOSES: RemoteServer, create_remote_server, remote_endpoint_name, kMaxConcurrentClients
#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include "remote/request_mailbox.h"

namespace witty {

// Up to kMaxConcurrentClients clients are served at the same time, each on its own thread;
// each connection carries one request line and gets one reply line.
constexpr size_t kMaxConcurrentClients = 8;

class RemoteServer {
public:
    virtual ~RemoteServer() = default;

    // `endpoint` is what remote_endpoint_name() returned. Returns false and fills `error` when the
    // endpoint cannot be created (also logged).
    virtual bool start(const std::string& endpoint, RequestMailbox& mailbox, std::string& error) = 0;
    virtual void stop() = 0;
};

// The server of this platform (a named pipe on Windows).
std::unique_ptr<RemoteServer> create_remote_server();

// UTF-8 name of the endpoint of the Witty process `process_id`.
std::string remote_endpoint_name(unsigned long process_id);

}  // namespace witty
