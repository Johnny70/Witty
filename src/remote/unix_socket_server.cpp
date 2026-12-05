// MODULE: remote/unix_socket_server
// RESPONSIBILITY: Implementation of UnixSocketServer.
// DEPENDS ON: remote/unix_socket_server.h, remote/remote_request.h, remote/json_text.h, log/log.h
// EXPOSES: see unix_socket_server.h
#include "remote/unix_socket_server.h"

#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <filesystem>
#include <system_error>

#include "log/log.h"
#include "remote/json_text.h"
#include "remote/remote_request.h"

namespace witty {

namespace {

constexpr int kClientIoTimeoutMilliseconds = 5000;
constexpr unsigned kUiAnswerTimeoutMilliseconds = 5000;
constexpr int kListenBacklog = 16;

// Creates the folder with mode 0700 when missing; refuses a folder of another user or one others can enter.
bool prepare_socket_folder(const std::filesystem::path& folder, std::string& error) {
    std::error_code code;
    std::filesystem::create_directories(folder, code);
    struct stat info = {};
    if (stat(folder.c_str(), &info) != 0 || !S_ISDIR(info.st_mode)) {
        error = "socket folder " + folder.string() + " cannot be used";
        return false;
    }
    if (info.st_uid != geteuid() || (info.st_mode & (S_IRWXG | S_IRWXO)) != 0) {
        if (info.st_uid != geteuid() || chmod(folder.c_str(), S_IRWXU) != 0) {
            error = "socket folder " + folder.string() + " is not private to this user";
            return false;
        }
    }
    return true;
}

}  // namespace

UnixSocketServer::~UnixSocketServer() { stop(); }

bool UnixSocketServer::start(const std::string& endpoint, RequestMailbox& mailbox, std::string& error) {
    path_ = endpoint;
    mailbox_ = &mailbox;
    struct sockaddr_un address = {};
    if (endpoint.empty() || endpoint.size() >= sizeof(address.sun_path)) {
        error = "socket path is empty or too long";
        log_error("remote", error);
        return false;
    }
    if (!prepare_socket_folder(std::filesystem::path(endpoint).parent_path(), error)) {
        log_error("remote", error);
        return false;
    }
    int wake[2] = {-1, -1};
    if (pipe(wake) != 0) {
        error = std::string("pipe: ") + std::strerror(errno);
        log_error("remote", error);
        return false;
    }
    wake_read_fd_ = wake[0];
    wake_write_fd_ = wake[1];
    address.sun_family = AF_UNIX;
    std::memcpy(address.sun_path, endpoint.c_str(), endpoint.size());
    unlink(endpoint.c_str());  // a socket left by a crashed process with the same id
    listen_fd_ = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    mode_t old_mask = umask(S_IRWXG | S_IRWXO);  // the socket is created 0600 from the start
    bool bound = listen_fd_ >= 0 && bind(listen_fd_, reinterpret_cast<struct sockaddr*>(&address), sizeof(address)) == 0;
    umask(old_mask);
    // bind creates the socket with 0777 minus umask = 0700; the owner needs only read and write.
    bound = bound && chmod(endpoint.c_str(), S_IRUSR | S_IWUSR) == 0;
    if (!bound || listen(listen_fd_, kListenBacklog) != 0) {
        error = std::string("cannot listen on ") + endpoint + ": " + std::strerror(errno);
        log_error("remote", error);
        stopping_ = false;
        stop();
        return false;
    }
    stopping_ = false;
    thread_ = std::thread([this] { accept_loop(); });
    return true;
}

void UnixSocketServer::accept_loop() {
    struct pollfd watched[2] = {{listen_fd_, POLLIN, 0}, {wake_read_fd_, POLLIN, 0}};
    while (!stopping_) {
        int ready = poll(watched, 2, -1);
        if (ready < 0 && errno == EINTR) {
            continue;
        }
        if (ready < 0 || (watched[1].revents & POLLIN) != 0) {
            break;
        }
        if ((watched[0].revents & POLLIN) != 0) {
            int client_fd = accept4(listen_fd_, nullptr, nullptr, SOCK_CLOEXEC);
            if (client_fd >= 0) {
                start_client_thread(client_fd);
            }
        }
    }
    join_all_clients();
}

// The thread owns `client_fd` and closes it. Beyond kMaxConcurrentClients a client is refused at once.
void UnixSocketServer::start_client_thread(int client_fd) {
    reap_finished_clients();
    struct ucred peer = {};
    socklen_t peer_size = sizeof(peer);
    if (getsockopt(client_fd, SOL_SOCKET, SO_PEERCRED, &peer, &peer_size) != 0 || peer.uid != geteuid()) {
        log_error("remote", "client of another user refused");
        ::close(client_fd);
        return;
    }
    if (clients_.size() >= kMaxConcurrentClients) {
        log_error("remote", "too many clients at once, request refused");
        write_all(client_fd, json_error_reply("too many clients at once") + "\n");
        ::close(client_fd);
        return;
    }
    ClientThread client;
    client.finished = std::make_shared<std::atomic<bool>>(false);
    client.thread = std::thread([this, client_fd, finished = client.finished] {
        serve_client(client_fd);
        ::close(client_fd);
        finished->store(true);
    });
    clients_.push_back(std::move(client));
}

void UnixSocketServer::reap_finished_clients() {
    for (auto client = clients_.begin(); client != clients_.end();) {
        if (client->finished->load()) {
            client->thread.join();
            client = clients_.erase(client);
        } else {
            ++client;
        }
    }
}

void UnixSocketServer::join_all_clients() {
    for (ClientThread& client : clients_) {
        client.thread.join();
    }
    clients_.clear();
}

void UnixSocketServer::stop() {
    stopping_ = true;
    if (wake_write_fd_ != -1) {
        const char wake = 'x';
        if (::write(wake_write_fd_, &wake, 1) != 1) {
            log_error("remote", "stop could not wake the accept thread");
        }
    }
    if (thread_.joinable()) {
        thread_.join();
    }
    if (listen_fd_ != -1) {
        ::close(listen_fd_);
        listen_fd_ = -1;
        unlink(path_.c_str());
    }
    for (int* descriptor : {&wake_read_fd_, &wake_write_fd_}) {
        if (*descriptor != -1) {
            ::close(*descriptor);
            *descriptor = -1;
        }
    }
}

bool UnixSocketServer::read_line(int client_fd, std::string& line) {
    line.clear();
    char buffer[4096];
    struct pollfd watched[2] = {{client_fd, POLLIN, 0}, {wake_read_fd_, POLLIN, 0}};
    bool complete = false;
    while (!complete && line.size() <= kMaxRemoteLineBytes) {
        int ready = poll(watched, 2, kClientIoTimeoutMilliseconds);
        if (ready < 0 && errno == EINTR) {
            continue;
        }
        if (ready <= 0 || (watched[1].revents & POLLIN) != 0) {
            break;  // timeout, stop request or failure
        }
        ssize_t received = ::read(client_fd, buffer, sizeof(buffer));
        if (received <= 0) {
            break;
        }
        line.append(buffer, static_cast<std::size_t>(received));
        std::size_t newline = line.find('\n');
        if (newline != std::string::npos) {
            line.resize(newline);
            complete = true;
        }
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return complete;
}

bool UnixSocketServer::write_all(int client_fd, const std::string& bytes) {
    std::size_t done = 0;
    while (done < bytes.size()) {
        struct pollfd watched = {client_fd, POLLOUT, 0};
        if (poll(&watched, 1, kClientIoTimeoutMilliseconds) <= 0) {
            return false;
        }
        ssize_t written = ::send(client_fd, bytes.data() + done, bytes.size() - done, MSG_NOSIGNAL);
        if (written < 0 && errno == EINTR) {
            continue;
        }
        if (written <= 0) {
            return false;
        }
        done += static_cast<std::size_t>(written);
    }
    return true;
}

void UnixSocketServer::serve_client(int client_fd) {
    std::string line;
    std::string reply;
    if (read_line(client_fd, line)) {
        reply = mailbox_->submit(line, kUiAnswerTimeoutMilliseconds);
    } else {
        reply = json_error_reply("no complete request line received");
        log_error("remote", "client sent no complete request line");
    }
    write_all(client_fd, reply + "\n");
}

}  // namespace witty
