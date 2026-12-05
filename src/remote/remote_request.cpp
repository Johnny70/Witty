// MODULE: remote/remote_request
// RESPONSIBILITY: Implementation of parse_remote_request: command table and argument rules.
// DEPENDS ON: remote/remote_request.h, remote/remote_arguments.h
// EXPOSES: see remote_request.h
#include "remote/remote_request.h"

#include "remote/remote_arguments.h"

namespace witty {

namespace {

using namespace ArgumentBit;

struct CommandRule {
    const char* name;
    RemoteCommand command;
    unsigned allowed;   // arguments the command accepts
    unsigned required;  // arguments that must be present
};

constexpr CommandRule kRules[] = {
    {"list", RemoteCommand::List, 0, 0},
    {"ls", RemoteCommand::Ls, 0, 0},
    {"new-tab", RemoteCommand::NewTab, 0, 0},
    {"split-right", RemoteCommand::SplitRight, 0, 0},
    {"split-down", RemoteCommand::SplitDown, 0, 0},
    {"close-pane", RemoteCommand::ClosePane, kPane, 0},
    {"select-tab", RemoteCommand::SelectTab, kIndex, kIndex},
    {"send-text", RemoteCommand::SendText, kPane | kText, kText},
    {"get-text", RemoteCommand::GetText, kPane | kExtent, 0},
    {"set-title", RemoteCommand::SetTitle, kIndex | kText, kText},
    {"focus-pane", RemoteCommand::FocusPane, kPane, kPane},
    {"close-tab", RemoteCommand::CloseTab, kIndex, 0},
    {"resize-pane", RemoteCommand::ResizePane, kPane | kAxis | kAmount, kAxis | kAmount},
    {"launch", RemoteCommand::Launch, kWhere | kText | kCwd, 0},
    {"send-key", RemoteCommand::SendKey, kPane | kKeys, kKeys},
    {"show-welcome", RemoteCommand::ShowWelcome, 0, 0},
};

const CommandRule* rule_for(const std::string& name) {
    for (const CommandRule& rule : kRules) {
        if (name == rule.name) {
            return &rule;
        }
    }
    return nullptr;
}

}  // namespace

bool parse_remote_request(const std::string& line, RemoteRequest& request, std::string& error) {
    request = RemoteRequest{};
    if (line.size() > kMaxRemoteLineBytes) {
        error = "request line too long";
        return false;
    }
    size_t position = line.find(' ');
    std::string name = line.substr(0, position);
    const CommandRule* rule = rule_for(name);
    if (rule == nullptr) {
        error = "unknown command: " + name.substr(0, 40);
        return false;
    }
    request.command = rule->command;
    unsigned seen = 0;
    while (position != std::string::npos) {
        size_t start = position + 1;
        bool rest_of_line = takes_rest_of_line(line.substr(start, 5));
        size_t end = rest_of_line ? std::string::npos : line.find(' ', start);
        std::string token = line.substr(start, end == std::string::npos ? std::string::npos : end - start);
        position = end;
        if (token.empty()) {
            continue;
        }
        unsigned argument = read_argument(token, request, error);
        if (argument == 0) {
            return false;
        }
        if ((rule->allowed & argument) == 0) {
            error = "argument not valid for " + name + ": " + token.substr(0, 40);
            return false;
        }
        seen |= argument;
    }
    if ((rule->required & ~seen) != 0) {
        error = name + " is missing a required argument";
        return false;
    }
    return true;
}

}  // namespace witty
