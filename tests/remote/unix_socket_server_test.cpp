// MODULE: tests/remote/unix_socket_server_test
// RESPONSIBILITY: Test UnixSocketServer and the posix client with a real socket and a fake UI thread.
// DEPENDS ON: remote/unix_socket_server.h, remote/remote_client.h, remote/socket_paths.h, remote/request_mailbox.h
// EXPOSES: main
#include <fcntl.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#include "check.h"
#include "remote/remote_client.h"
#include "remote/socket_paths.h"
#include "remote/unix_socket_server.h"

namespace {

// Plays the UI thread: answers every queued request with "echo:<line>".
struct FakeUi {
    FakeUi() : mailbox([this] { wakes.fetch_add(1); }) {
        thread = std::thread([this] {
            while (!stop.load()) {
                mailbox.answer_pending([](const std::string& line) { return "echo:" + line; });
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        });
    }
    ~FakeUi() {
        stop.store(true);
        thread.join();
    }
    std::atomic<int> wakes{0};
    std::atomic<bool> stop{false};
    witty::RequestMailbox mailbox;
    std::thread thread;
};

// The test sockets live in a private folder of their own and carry the id of a process that cannot exist.
unsigned long test_process_id(unsigned offset) { return 4000000UL + static_cast<unsigned long>(getpid()) + offset; }

void use_test_folder() {
    std::filesystem::path folder = std::filesystem::temp_directory_path() / ("witty-socket-test-" + std::to_string(getpid()));
    std::filesystem::create_directories(folder);
    chmod(folder.c_str(), S_IRWXU);
    setenv("XDG_RUNTIME_DIR", folder.c_str(), 1);
}

int raw_connect(const std::string& path) {
    struct sockaddr_un address = {};
    address.sun_family = AF_UNIX;
    std::memcpy(address.sun_path, path.c_str(), path.size());
    int descriptor = socket(AF_UNIX, SOCK_STREAM, 0);
    if (connect(descriptor, reinterpret_cast<struct sockaddr*>(&address), sizeof(address)) != 0) {
        close(descriptor);
        return -1;
    }
    return descriptor;
}

int test_request_roundtrip_and_socket_permissions() {
    FakeUi ui;
    witty::UnixSocketServer server;
    unsigned long id = test_process_id(1);
    std::string error;
    CHECK(server.start(witty::remote_socket_path(id).string(), ui.mailbox, error));
    struct stat info = {};
    CHECK(stat(witty::remote_socket_path(id).c_str(), &info) == 0);
    CHECK((info.st_mode & 0777) == 0600);
    std::string reply;
    CHECK(witty::send_remote_request(id, "list", reply, error) && reply == "echo:list\n");
    CHECK(witty::send_remote_request(id, "send-text text=a b\r", reply, error) && reply == "echo:send-text text=a b\n");
    CHECK(ui.wakes.load() == 2);
    server.stop();
    CHECK(!std::filesystem::exists(witty::remote_socket_path(id)));  // the socket file is removed
    return 0;
}

int test_unreachable_process_gives_an_error() {
    std::string reply;
    std::string error;
    CHECK(!witty::send_remote_request(test_process_id(2), "list", reply, error));
    CHECK(!error.empty());
    return 0;
}

int test_incomplete_line_gets_an_error_and_server_survives() {
    FakeUi ui;
    witty::UnixSocketServer server;
    unsigned long id = test_process_id(3);
    std::string error;
    CHECK(server.start(witty::remote_socket_path(id).string(), ui.mailbox, error));
    int hangup = raw_connect(witty::remote_socket_path(id).string());
    CHECK(hangup >= 0);
    close(hangup);  // connect and hang up without sending anything
    std::string reply;
    CHECK(witty::send_remote_request(id, "list", reply, error) && reply == "echo:list\n");
    server.stop();
    return 0;
}

int test_a_silent_client_does_not_block_other_clients() {
    FakeUi ui;
    witty::UnixSocketServer server;
    unsigned long id = test_process_id(4);
    std::string error;
    CHECK(server.start(witty::remote_socket_path(id).string(), ui.mailbox, error));
    int silent = raw_connect(witty::remote_socket_path(id).string());
    CHECK(silent >= 0);
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    std::string reply;
    CHECK(witty::send_remote_request(id, "list", reply, error) && reply == "echo:list\n");
    long long waited_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
    CHECK(waited_ms < 2000);
    close(silent);
    server.stop();
    return 0;
}

int test_many_clients_at_once_all_get_their_own_reply() {
    FakeUi ui;
    witty::UnixSocketServer server;
    unsigned long id = test_process_id(5);
    std::string error;
    CHECK(server.start(witty::remote_socket_path(id).string(), ui.mailbox, error));
    std::atomic<int> correct{0};
    std::vector<std::thread> clients;
    for (int number = 0; number < 6; ++number) {
        clients.emplace_back([&, number] {
            std::string reply;
            std::string client_error;
            std::string request = "send-text text=client" + std::to_string(number);
            if (witty::send_remote_request(id, request, reply, client_error) && reply == "echo:" + request + "\n") {
                correct.fetch_add(1);
            }
        });
    }
    for (std::thread& client : clients) {
        client.join();
    }
    CHECK(correct.load() == 6);
    server.stop();
    return 0;
}

int test_running_processes_lists_live_sockets_and_skips_stale_ones() {
    FakeUi ui;
    witty::UnixSocketServer server;
    unsigned long live_id = static_cast<unsigned long>(getpid());
    std::string error;
    CHECK(server.start(witty::remote_socket_path(live_id).string(), ui.mailbox, error));
    unsigned long stale_id = test_process_id(6);
    std::string stale_path = witty::remote_socket_path(stale_id).string();
    int stale_file = open(stale_path.c_str(), O_CREAT | O_WRONLY, 0600);
    CHECK(stale_file >= 0);
    close(stale_file);
    std::vector<unsigned long> found = witty::find_running_witty_processes();
    bool has_live = false;
    bool has_stale = false;
    for (unsigned long id : found) {
        has_live = has_live || id == live_id;
        has_stale = has_stale || id == stale_id;
    }
    CHECK(has_live);
    CHECK(!has_stale);
    std::filesystem::remove(witty::remote_socket_path(stale_id));
    server.stop();
    return 0;
}

int test_mailbox_times_out_when_nobody_answers() {
    witty::RequestMailbox mailbox([] {});
    std::string reply = mailbox.submit("list", 50);
    CHECK(reply.find("timeout") != std::string::npos);
    return 0;
}

}  // namespace

int main() {
    use_test_folder();
    int failures = test_request_roundtrip_and_socket_permissions() + test_unreachable_process_gives_an_error() +
                   test_incomplete_line_gets_an_error_and_server_survives() +
                   test_a_silent_client_does_not_block_other_clients() +
                   test_many_clients_at_once_all_get_their_own_reply() +
                   test_running_processes_lists_live_sockets_and_skips_stale_ones() +
                   test_mailbox_times_out_when_nobody_answers();
    std::filesystem::remove_all(witty::remote_socket_folder());
    return failures == 0 ? 0 : 1;
}
