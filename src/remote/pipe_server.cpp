// MODULE: remote/pipe_server
// RESPONSIBILITY: Implementation of PipeServer.
// DEPENDS ON: remote/pipe_server.h, remote/remote_request.h, remote/json_text.h, log/log.h
// EXPOSES: see pipe_server.h
#include "remote/pipe_server.h"

#include "text/text_encoding.h"

#include <sddl.h>

#include "log/log.h"
#include "remote/pipe_security.h"
#include "remote/json_text.h"
#include "remote/remote_request.h"

namespace witty {

namespace {

constexpr DWORD kClientIoTimeoutMilliseconds = 5000;
constexpr unsigned kUiAnswerTimeoutMilliseconds = 5000;
constexpr DWORD kPipeBufferBytes = 64 * 1024;

}  // namespace

std::wstring remote_pipe_name(unsigned long process_id) {
    return L"\\\\.\\pipe\\witty-" + std::to_wstring(process_id);
}

PipeServer::~PipeServer() { stop(); }

HANDLE PipeServer::create_pipe_instance() {
    std::wstring sddl;
    if (!current_user_only_sddl(sddl)) {
        return INVALID_HANDLE_VALUE;
    }
    SECURITY_ATTRIBUTES attributes = {};
    attributes.nLength = sizeof(attributes);
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(), SDDL_REVISION_1,
                                                              &attributes.lpSecurityDescriptor, nullptr)) {
        log_error("remote", "security descriptor failed, error " + std::to_string(GetLastError()));
        return INVALID_HANDLE_VALUE;
    }
    // No FILE_FLAG_FIRST_PIPE_INSTANCE: it would forbid creating the next instance while the
    // previous one is still being closed. The name contains the process id, and the ACL keeps
    // other users out.
    DWORD open_mode = PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED;
    HANDLE pipe = CreateNamedPipeW(pipe_name_.c_str(), open_mode,
                                   PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, PIPE_UNLIMITED_INSTANCES,
                                   kPipeBufferBytes, kPipeBufferBytes, 0, &attributes);
    DWORD create_error = GetLastError();
    LocalFree(attributes.lpSecurityDescriptor);
    if (pipe == INVALID_HANDLE_VALUE) {
        log_error("remote", "CreateNamedPipe failed, error " + std::to_string(create_error));
    }
    return pipe;
}

bool PipeServer::start(const std::string& endpoint, RequestMailbox& mailbox, std::string& error) {
    pipe_name_ = utf16_from_utf8(endpoint);
    mailbox_ = &mailbox;
    stop_event_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (stop_event_ == nullptr) {
        error = "CreateEvent failed";
        log_error("remote", error);
        return false;
    }
    // The first instance is created here so that a failure is reported to the caller.
    HANDLE first = create_pipe_instance();
    if (first == INVALID_HANDLE_VALUE) {
        error = "could not create the remote control pipe";
        CloseHandle(stop_event_);
        stop_event_ = nullptr;
        return false;
    }
    thread_ = std::thread([this, first] { accept_loop(first); });
    return true;
}

void PipeServer::accept_loop(HANDLE first_instance) {
    HANDLE pipe = first_instance;
    while (pipe != INVALID_HANDLE_VALUE) {
        bool client_connected = accept_client(pipe);
        // A new instance is listening before the client is served, so that a client that
        // reconnects right after its reply never finds the pipe without a free instance.
        bool stopping = WaitForSingleObject(stop_event_, 0) == WAIT_OBJECT_0;
        HANDLE next = stopping ? INVALID_HANDLE_VALUE : create_pipe_instance();
        if (client_connected) {
            start_client_thread(pipe);
        } else {
            CloseHandle(pipe);
        }
        pipe = next;
    }
    join_all_clients();
}

// The thread owns `pipe` and closes it. Beyond kMaxConcurrentClients a client is refused at once.
void PipeServer::start_client_thread(HANDLE pipe) {
    reap_finished_clients();
    if (clients_.size() >= kMaxConcurrentClients) {
        log_error("remote", "too many clients at once, request refused");
        write_all(pipe, json_error_reply("too many clients at once") + "\n");
        FlushFileBuffers(pipe);
        DisconnectNamedPipe(pipe);
        CloseHandle(pipe);
        return;
    }
    ClientThread client;
    client.finished = std::make_shared<std::atomic<bool>>(false);
    client.thread = std::thread([this, pipe, finished = client.finished] {
        serve_client(pipe);
        CloseHandle(pipe);
        finished->store(true);
    });
    clients_.push_back(std::move(client));
}

void PipeServer::reap_finished_clients() {
    for (auto client = clients_.begin(); client != clients_.end();) {
        if (client->finished->load()) {
            client->thread.join();
            client = clients_.erase(client);
        } else {
            ++client;
        }
    }
}

void PipeServer::join_all_clients() {
    for (ClientThread& client : clients_) {
        client.thread.join();
    }
    clients_.clear();
}

void PipeServer::stop() {
    if (stop_event_ == nullptr) {
        return;
    }
    SetEvent(stop_event_);
    if (thread_.joinable()) {
        thread_.join();
    }
    CloseHandle(stop_event_);
    stop_event_ = nullptr;
}

// Waits for a pending overlapped call; false on timeout, stop request or failure (call cancelled).
bool PipeServer::wait_for_io(HANDLE pipe, OVERLAPPED& overlapped, DWORD& transferred) {
    HANDLE handles[2] = {overlapped.hEvent, stop_event_};
    DWORD waited = WaitForMultipleObjects(2, handles, FALSE, kClientIoTimeoutMilliseconds);
    if (waited != WAIT_OBJECT_0) {
        CancelIoEx(pipe, &overlapped);
        GetOverlappedResult(pipe, &overlapped, &transferred, TRUE);
        return false;
    }
    return GetOverlappedResult(pipe, &overlapped, &transferred, FALSE) != 0;
}

bool PipeServer::read_line(HANDLE pipe, std::string& line) {
    line.clear();
    OVERLAPPED overlapped = {};
    overlapped.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    char buffer[4096];
    bool complete = false;
    while (!complete && line.size() <= kMaxRemoteLineBytes) {
        ResetEvent(overlapped.hEvent);
        DWORD transferred = 0;
        BOOL started = ReadFile(pipe, buffer, sizeof(buffer), nullptr, &overlapped);
        if (!started && GetLastError() != ERROR_IO_PENDING) {
            break;
        }
        if (!wait_for_io(pipe, overlapped, transferred) || transferred == 0) {
            break;
        }
        line.append(buffer, transferred);
        size_t newline = line.find('\n');
        if (newline != std::string::npos) {
            line.resize(newline);
            complete = true;
        }
    }
    CloseHandle(overlapped.hEvent);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return complete;
}

bool PipeServer::write_all(HANDLE pipe, const std::string& bytes) {
    OVERLAPPED overlapped = {};
    overlapped.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    DWORD transferred = 0;
    BOOL started = WriteFile(pipe, bytes.data(), static_cast<DWORD>(bytes.size()), nullptr, &overlapped);
    bool ok = started || GetLastError() == ERROR_IO_PENDING;
    ok = ok && wait_for_io(pipe, overlapped, transferred) && transferred == bytes.size();
    CloseHandle(overlapped.hEvent);
    return ok;
}

bool PipeServer::accept_client(HANDLE pipe) {
    OVERLAPPED connect = {};
    connect.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    BOOL connected = ConnectNamedPipe(pipe, &connect);
    DWORD connect_error = GetLastError();
    bool client_is_there = connected || connect_error == ERROR_PIPE_CONNECTED;
    if (!client_is_there && connect_error == ERROR_IO_PENDING) {
        HANDLE handles[2] = {connect.hEvent, stop_event_};
        client_is_there = WaitForMultipleObjects(2, handles, FALSE, INFINITE) == WAIT_OBJECT_0;
        if (!client_is_there) {
            CancelIoEx(pipe, &connect);
        }
    }
    CloseHandle(connect.hEvent);
    return client_is_there;
}

void PipeServer::serve_client(HANDLE pipe) {
    std::string line;
    std::string reply;
    if (read_line(pipe, line)) {
        reply = mailbox_->submit(line, kUiAnswerTimeoutMilliseconds);
    } else {
        reply = json_error_reply("no complete request line received");
        log_error("remote", "client sent no complete request line");
    }
    write_all(pipe, reply + "\n");
    FlushFileBuffers(pipe);
    DisconnectNamedPipe(pipe);
}

}  // namespace witty
