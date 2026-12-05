// MODULE: tests/remote/remote_client_test
// RESPONSIBILITY: Test the remote client against a real server and against a process that does not exist.
// DEPENDS ON: remote/remote_client.h, remote/remote_server.h, remote/request_mailbox.h
// EXPOSES: main
#include <windows.h>

#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "check.h"
#include "remote/remote_client.h"
#include "remote/remote_server.h"

namespace {

int test_unknown_process_gives_an_error() {
    std::string reply;
    std::string error;
    CHECK(!witty::send_remote_request(4000000000UL, "list", reply, error));
    CHECK(error.find("cannot open") != std::string::npos);
    return 0;
}

int test_request_reaches_the_server_and_the_reply_comes_back() {
    std::atomic<bool> stop{false};
    witty::RequestMailbox mailbox([] {});
    std::thread ui([&] {
        while (!stop.load()) {
            mailbox.answer_pending([](const std::string& line) { return "echo:" + line; });
            Sleep(5);
        }
    });
    unsigned long fake_process_id = GetCurrentProcessId() + 100020;
    std::unique_ptr<witty::RemoteServer> server = witty::create_remote_server();
    std::string error;
    bool started = server->start(witty::remote_endpoint_name(fake_process_id), mailbox, error);
    std::string reply;
    bool sent = started && witty::send_remote_request(fake_process_id, "list", reply, error);
    std::vector<unsigned long> running = witty::find_running_witty_processes();
    bool found = false;
    for (unsigned long process_id : running) {
        found = found || process_id == fake_process_id;
    }
    server->stop();
    stop.store(true);
    ui.join();
    CHECK(started && sent);
    CHECK(reply == "echo:list\n");
    CHECK(found);
    return 0;
}

}  // namespace

int main() {
    int failures = test_unknown_process_gives_an_error() + test_request_reaches_the_server_and_the_reply_comes_back();
    return failures == 0 ? 0 : 1;
}
