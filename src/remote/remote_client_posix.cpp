// MODULE: remote/remote_client_posix
// RESPONSIBILITY: Unix socket client of the remote control protocol.
// DEPENDS ON: remote/remote_client.h, remote/socket_paths.h, POSIX sockets
// EXPOSES: see remote_client.h
#include "remote/remote_client.h"

#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <filesystem>
#include <system_error>

#include "remote/remote_request.h"
#include "remote/socket_paths.h"

namespace witty {

namespace {

constexpr int kReplyTimeoutMilliseconds = 10000;
constexpr std::size_t kMaxReplyBytes = 256 * 1024;

int connect_to(const std::string& path) {
    struct sockaddr_un address = {};
    if (path.size() >= sizeof(address.sun_path)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    address.sun_family = AF_UNIX;
    std::memcpy(address.sun_path, path.c_str(), path.size());
    int descriptor = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (descriptor < 0) {
        return -1;
    }
    if (connect(descriptor, reinterpret_cast<struct sockaddr*>(&address), sizeof(address)) != 0) {
        int saved = errno;
        ::close(descriptor);
        errno = saved;
        return -1;
    }
    return descriptor;
}

bool send_all(int descriptor, const std::string& bytes) {
    std::size_t done = 0;
    while (done < bytes.size()) {
        ssize_t written = ::send(descriptor, bytes.data() + done, bytes.size() - done, MSG_NOSIGNAL);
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

// Reads until the server closes the connection (it sends one line and hangs up).
bool read_reply(int descriptor, std::string& reply) {
    reply.clear();
    char buffer[4096];
    while (reply.size() <= kMaxReplyBytes) {
        struct pollfd watched = {descriptor, POLLIN, 0};
        int ready = poll(&watched, 1, kReplyTimeoutMilliseconds);
        if (ready < 0 && errno == EINTR) {
            continue;
        }
        if (ready <= 0) {
            return false;
        }
        ssize_t received = ::read(descriptor, buffer, sizeof(buffer));
        if (received < 0 && errno == EINTR) {
            continue;
        }
        if (received < 0) {
            return false;
        }
        if (received == 0) {
            break;
        }
        reply.append(buffer, static_cast<std::size_t>(received));
    }
    return !reply.empty();
}

}  // namespace

bool send_remote_request(unsigned long process_id, const std::string& request_line, std::string& reply,
                         std::string& error) {
    int descriptor = connect_to(remote_socket_path(process_id).string());
    if (descriptor < 0) {
        error = "cannot connect to process " + std::to_string(process_id) + " (" + std::strerror(errno) + ")";
        return false;
    }
    bool answered = send_all(descriptor, request_line + "\n") && read_reply(descriptor, reply);
    ::close(descriptor);
    if (!answered) {
        error = "no reply from process " + std::to_string(process_id);
        return false;
    }
    return true;
}

std::vector<unsigned long> find_running_witty_processes() {
    std::vector<unsigned long> process_ids;
    std::error_code code;
    for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(remote_socket_folder(), code)) {
        std::optional<unsigned long> process_id = process_id_of_socket_file(entry.path().filename().string());
        // A socket of a process that no longer exists is stale and skipped.
        if (process_id.has_value() && (kill(static_cast<pid_t>(*process_id), 0) == 0 || errno == EPERM)) {
            process_ids.push_back(*process_id);
        }
    }
    return process_ids;
}

}  // namespace witty
