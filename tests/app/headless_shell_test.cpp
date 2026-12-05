// MODULE: tests/app/headless_shell_test
// RESPONSIBILITY: Linux exit test of phase 2: a real /bin/sh runs in a Workspace behind a pty, and a client
//                 outside the process types into it and reads the screen text over the Unix socket.
// DEPENDS ON: app/workspace.h, app/remote_executor.h, remote/unix_socket_server.h, remote/remote_client.h
// EXPOSES: main
#include <stdlib.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>
#include <thread>

#include "app/remote_executor.h"
#include "app/workspace.h"
#include "check.h"
#include "remote/remote_client.h"
#include "remote/request_mailbox.h"
#include "remote/socket_paths.h"
#include "remote/unix_socket_server.h"

namespace {

constexpr int kWaitMilliseconds = 10000;

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// The client side, like wittyctl: asks for the screen until `expected` shows up or the time is over.
bool screen_shows(unsigned long process_id, const std::string& expected) {
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::milliseconds(kWaitMilliseconds)) {
        std::string reply;
        std::string error;
        if (witty::send_remote_request(process_id, "get-text", reply, error) && contains(reply, expected)) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return false;
}

int test_keys_typed_over_the_socket_reach_a_real_shell_and_the_screen_can_be_read() {
    std::filesystem::path folder = std::filesystem::temp_directory_path() / ("witty-headless-" + std::to_string(getpid()));
    std::filesystem::create_directories(folder);
    CHECK(setenv("XDG_RUNTIME_DIR", folder.c_str(), 1) == 0);
    unsigned long process_id = static_cast<unsigned long>(getpid());

    witty::Config config;
    witty::Workspace workspace(config, L"/bin/sh", [] {});
    workspace.set_area(witty::Rect{0, 40, 800, 600}, 10.0f, 20.0f);
    witty::RequestMailbox mailbox([] {});
    witty::UnixSocketServer server;
    std::string error;
    CHECK(server.start(witty::remote_socket_path(process_id).string(), mailbox, error));

    // The test thread plays the UI thread: it pumps shell output and executes queued requests.
    std::atomic<bool> client_done{false};
    std::atomic<bool> typed_ok{false};
    std::atomic<bool> screen_ok{false};
    std::thread client([&] {
        std::string reply;
        std::string client_error;
        bool tab_ok = witty::send_remote_request(process_id, "new-tab", reply, client_error) && contains(reply, "\"ok\":true");
        bool text_ok = witty::send_remote_request(process_id, "send-text text=echo WITTY_$((20+22))\\r", reply, client_error) &&
                       contains(reply, "\"ok\":true");
        typed_ok = tab_ok && text_ok;
        screen_ok = screen_shows(process_id, "WITTY_42");  // only the shell's own arithmetic produces 42
        client_done = true;
    });
    while (!client_done.load()) {
        workspace.process_output();
        mailbox.answer_pending([&](const std::string& line) { return witty::execute_remote_line(workspace, line); });
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    client.join();
    server.stop();
    workspace.stop_all();
    std::filesystem::remove_all(folder);
    CHECK(typed_ok.load());
    CHECK(screen_ok.load());
    return 0;
}

}  // namespace

int main() {
    int failures = test_keys_typed_over_the_socket_reach_a_real_shell_and_the_screen_can_be_read();
    return failures == 0 ? 0 : 1;
}
