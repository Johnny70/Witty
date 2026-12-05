// MODULE: remote/pipe_server
// RESPONSIBILITY: Serve the remote control protocol on a named pipe that only the current user can open.
// DEPENDS ON: Win32, remote/remote_server.h, remote/remote_request.h, log/log.h
// EXPOSES: PipeServer, remote_pipe_name (the wide pipe name, also used by wittyctl)
#pragma once

#include <windows.h>

#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "remote/remote_server.h"

namespace witty {

// \\.\pipe\witty-<process id>
std::wstring remote_pipe_name(unsigned long process_id);

class PipeServer final : public RemoteServer {
public:
    PipeServer() = default;
    ~PipeServer() override;
    PipeServer(const PipeServer&) = delete;
    PipeServer& operator=(const PipeServer&) = delete;

    bool start(const std::string& endpoint, RequestMailbox& mailbox, std::string& error) override;
    void stop() override;

private:
    struct ClientThread {
        std::thread thread;
        std::shared_ptr<std::atomic<bool>> finished;
    };

    HANDLE create_pipe_instance();
    void accept_loop(HANDLE first_instance);
    void start_client_thread(HANDLE pipe);
    void reap_finished_clients();
    void join_all_clients();
    bool accept_client(HANDLE pipe);
    void serve_client(HANDLE pipe);
    bool read_line(HANDLE pipe, std::string& line);
    bool write_all(HANDLE pipe, const std::string& bytes);
    bool wait_for_io(HANDLE pipe, OVERLAPPED& overlapped, DWORD& transferred);

    std::wstring pipe_name_;
    RequestMailbox* mailbox_ = nullptr;
    HANDLE stop_event_ = nullptr;
    std::thread thread_;
    std::vector<ClientThread> clients_;  // only touched by thread_ (and stop() after it ended)
};

}  // namespace witty
