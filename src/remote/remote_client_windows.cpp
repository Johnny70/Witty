// MODULE: remote/remote_client_windows
// RESPONSIBILITY: Windows named pipe client of the remote control protocol.
// DEPENDS ON: remote/remote_client.h, remote/pipe_server.h (pipe name), Win32
// EXPOSES: see remote_client.h
#include "remote/remote_client.h"

#include <windows.h>

#include <cstdlib>

#include "remote/pipe_server.h"

namespace witty {

namespace {

constexpr DWORD kReplyBufferBytes = 256 * 1024;
// Several clients may connect at once; each retry waits for a free pipe instance.
constexpr int kPipeBusyRetries = 20;
constexpr DWORD kBusyWaitMilliseconds = 2000;

// A busy pipe means the server is between two clients: wait for a free instance and retry.
HANDLE open_pipe(const std::wstring& pipe_name) {
    for (int attempt = 0; attempt < kPipeBusyRetries; ++attempt) {
        HANDLE pipe = CreateFileW(pipe_name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (pipe != INVALID_HANDLE_VALUE || GetLastError() != ERROR_PIPE_BUSY) {
            return pipe;
        }
        WaitNamedPipeW(pipe_name.c_str(), kBusyWaitMilliseconds);
    }
    return INVALID_HANDLE_VALUE;
}

}  // namespace

bool send_remote_request(unsigned long process_id, const std::string& request_line, std::string& reply,
                         std::string& error) {
    HANDLE pipe = open_pipe(remote_pipe_name(process_id));
    if (pipe == INVALID_HANDLE_VALUE) {
        error = "cannot open the pipe of process " + std::to_string(process_id) + " (error " +
                std::to_string(GetLastError()) + ")";
        return false;
    }
    std::string wire = request_line + "\n";
    DWORD written = 0;
    bool sent = WriteFile(pipe, wire.data(), static_cast<DWORD>(wire.size()), &written, nullptr) != 0;
    std::vector<char> buffer(kReplyBufferBytes);
    DWORD received = 0;
    bool got_reply = sent && ReadFile(pipe, buffer.data(), kReplyBufferBytes, &received, nullptr) != 0;
    CloseHandle(pipe);
    if (!got_reply) {
        error = "no reply from process " + std::to_string(process_id);
        return false;
    }
    reply.assign(buffer.data(), received);
    return true;
}

std::vector<unsigned long> find_running_witty_processes() {
    std::vector<unsigned long> process_ids;
    WIN32_FIND_DATAW found;
    HANDLE search = FindFirstFileW(L"\\\\.\\pipe\\witty-*", &found);
    if (search == INVALID_HANDLE_VALUE) {
        return process_ids;
    }
    do {
        std::wstring name = found.cFileName;
        process_ids.push_back(std::wcstoul(name.c_str() + std::wstring(L"witty-").size(), nullptr, 10));
    } while (FindNextFileW(search, &found));
    FindClose(search);
    return process_ids;
}

}  // namespace witty
