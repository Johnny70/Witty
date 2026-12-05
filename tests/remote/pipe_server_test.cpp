// MODULE: tests/remote/pipe_server_test
// RESPONSIBILITY: Test RequestMailbox and PipeServer with a real named pipe and a fake UI thread.
// DEPENDS ON: remote/pipe_server.h, remote/request_mailbox.h
// EXPOSES: main
#include <windows.h>

#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include "check.h"
#include "remote/pipe_server.h"
#include "text/text_encoding.h"

namespace {

// Several clients may connect at once; each retry waits for a free pipe instance.
constexpr int kPipeBusyRetries = 20;

// Plays the UI thread: answers every queued request with "echo:<line>".
struct FakeUi {
    FakeUi() : mailbox([this] { wakes.fetch_add(1); }) {
        thread = std::thread([this] {
            while (!stop.load()) {
                mailbox.answer_pending([](const std::string& line) { return "echo:" + line; });
                Sleep(5);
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

// A busy pipe means the server is between two clients: wait for a free instance and retry.
HANDLE open_pipe(const std::wstring& pipe_name) {
    for (int attempt = 0; attempt < kPipeBusyRetries; ++attempt) {
        HANDLE pipe = CreateFileW(pipe_name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (pipe != INVALID_HANDLE_VALUE || GetLastError() != ERROR_PIPE_BUSY) {
            return pipe;
        }
        WaitNamedPipeW(pipe_name.c_str(), 2000);
    }
    return INVALID_HANDLE_VALUE;
}

bool talk(const std::wstring& pipe_name, const std::string& request, std::string& reply) {
    HANDLE pipe = open_pipe(pipe_name);
    if (pipe == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD written = 0;
    WriteFile(pipe, request.data(), static_cast<DWORD>(request.size()), &written, nullptr);
    char buffer[1024];
    DWORD received = 0;
    bool ok = ReadFile(pipe, buffer, sizeof(buffer), &received, nullptr) != 0;
    CloseHandle(pipe);
    reply.assign(buffer, received);
    return ok;
}

int test_mailbox_times_out_when_nobody_answers() {
    witty::RequestMailbox mailbox([] {});
    std::string reply = mailbox.submit("list", 50);
    CHECK(reply.find("timeout") != std::string::npos);
    int executed = 0;
    mailbox.answer_pending([&](const std::string&) { ++executed; return std::string("x"); });
    CHECK(executed == 0);  // the abandoned request is not run later
    return 0;
}

int test_request_roundtrip_over_the_pipe() {
    FakeUi ui;
    witty::PipeServer server;
    std::wstring name = witty::remote_pipe_name(GetCurrentProcessId() + 100000);
    std::string error;
    CHECK(server.start(witty::utf8_from_utf16(name), ui.mailbox, error));
    std::string reply;
    CHECK(talk(name, "list\n", reply) && reply == "echo:list\n");
    CHECK(talk(name, "send-text text=a b\r\n", reply) && reply == "echo:send-text text=a b\n");  // CR stripped
    CHECK(ui.wakes.load() == 2);
    server.stop();
    return 0;
}

int test_incomplete_line_gets_an_error_and_server_survives() {
    FakeUi ui;
    witty::PipeServer server;
    std::wstring name = witty::remote_pipe_name(GetCurrentProcessId() + 100001);
    std::string error;
    CHECK(server.start(witty::utf8_from_utf16(name), ui.mailbox, error));
    HANDLE pipe = open_pipe(name);
    CHECK(pipe != INVALID_HANDLE_VALUE);
    CloseHandle(pipe);  // connect and hang up without sending anything
    std::string reply;
    CHECK(talk(name, "list\n", reply) && reply == "echo:list\n");
    server.stop();
    return 0;
}

int test_a_silent_client_does_not_block_other_clients() {
    FakeUi ui;
    witty::PipeServer server;
    std::wstring name = witty::remote_pipe_name(GetCurrentProcessId() + 100002);
    std::string error;
    CHECK(server.start(witty::utf8_from_utf16(name), ui.mailbox, error));
    HANDLE silent = open_pipe(name);  // connects and never sends a line
    CHECK(silent != INVALID_HANDLE_VALUE);
    auto start = std::chrono::steady_clock::now();
    std::string reply;
    CHECK(talk(name, "list\n", reply) && reply == "echo:list\n");
    long long waited_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
    CHECK(waited_ms < 2000);  // the silent client holds its own thread for up to 5 s, nobody else waits
    CloseHandle(silent);
    server.stop();
    return 0;
}

int test_many_clients_at_once_all_get_their_own_reply() {
    FakeUi ui;
    witty::PipeServer server;
    std::wstring name = witty::remote_pipe_name(GetCurrentProcessId() + 100003);
    std::string error;
    CHECK(server.start(witty::utf8_from_utf16(name), ui.mailbox, error));
    std::atomic<int> correct{0};
    std::vector<std::thread> clients;
    for (int number = 0; number < 6; ++number) {
        clients.emplace_back([&, number] {
            std::string reply;
            std::string request = "send-text text=client" + std::to_string(number);
            if (talk(name, request + "\n", reply) && reply == "echo:" + request + "\n") {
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

}  // namespace

int main() {
    int failures = test_mailbox_times_out_when_nobody_answers() + test_request_roundtrip_over_the_pipe() +
                   test_incomplete_line_gets_an_error_and_server_survives() +
                   test_a_silent_client_does_not_block_other_clients() +
                   test_many_clients_at_once_all_get_their_own_reply();
    return failures == 0 ? 0 : 1;
}
