// MODULE: remote/unix_socket_server
// RESPONSIBILITY: Serve the remote control protocol on a Unix socket that only the current user can open.
// DEPENDS ON: POSIX sockets, remote/remote_server.h, remote/remote_request.h, log/log.h
// EXPOSES: UnixSocketServer
#pragma once

#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "remote/remote_server.h"

namespace witty {

class UnixSocketServer final : public RemoteServer {
public:
    UnixSocketServer() = default;
    ~UnixSocketServer() override;
    UnixSocketServer(const UnixSocketServer&) = delete;
    UnixSocketServer& operator=(const UnixSocketServer&) = delete;

    // `endpoint` is the socket file path; its folder is created (0700) when missing and must belong to this user.
    bool start(const std::string& endpoint, RequestMailbox& mailbox, std::string& error) override;
    void stop() override;

private:
    struct ClientThread {
        std::thread thread;
        std::shared_ptr<std::atomic<bool>> finished;
    };

    void accept_loop();
    void start_client_thread(int client_fd);
    void reap_finished_clients();
    void join_all_clients();
    void serve_client(int client_fd);
    bool read_line(int client_fd, std::string& line);
    bool write_all(int client_fd, const std::string& bytes);

    std::string path_;
    RequestMailbox* mailbox_ = nullptr;
    int listen_fd_ = -1;
    int wake_read_fd_ = -1;
    int wake_write_fd_ = -1;
    std::atomic<bool> stopping_{false};
    std::thread thread_;
    std::vector<ClientThread> clients_;  // only touched by thread_ (and stop() after it ended)
};

}  // namespace witty
