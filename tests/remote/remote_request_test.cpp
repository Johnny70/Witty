// MODULE: tests/remote/remote_request_test
// RESPONSIBILITY: Test request line parsing, text escapes and JSON quoting.
// DEPENDS ON: remote/remote_request.h, remote/json_text.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "remote/json_text.h"
#include "remote/remote_request.h"

namespace {

int test_simple_commands_parse() {
    witty::RemoteRequest request;
    std::string error;
    CHECK(witty::parse_remote_request("list", request, error) && request.command == witty::RemoteCommand::List);
    CHECK(witty::parse_remote_request("split-down", request, error) &&
          request.command == witty::RemoteCommand::SplitDown);
    CHECK(witty::parse_remote_request("select-tab index=2", request, error) && request.tab_index == 2);
    CHECK(witty::parse_remote_request("get-text pane=7", request, error) && request.pane_id == 7);
    return 0;
}

int test_send_text_decodes_escapes_and_keeps_spaces() {
    witty::RemoteRequest request;
    std::string error;
    CHECK(witty::parse_remote_request("send-text pane=3 text=echo  hi\\r\\n\\x41\\e\\\\", request, error));
    CHECK(request.pane_id == 3);
    CHECK(request.text == "echo  hi\r\nA\x1b\\");
    return 0;
}

int test_text_may_contain_key_like_words() {
    witty::RemoteRequest request;
    std::string error;
    CHECK(witty::parse_remote_request("send-text text=pane=9 index=4", request, error));
    CHECK(request.pane_id == 0 && request.text == "pane=9 index=4");
    return 0;
}

int test_bad_requests_are_rejected_with_a_message() {
    witty::RemoteRequest request;
    std::string error;
    CHECK(!witty::parse_remote_request("", request, error) && !error.empty());
    CHECK(!witty::parse_remote_request("bogus", request, error));
    CHECK(!witty::parse_remote_request("list pane=0", request, error));
    CHECK(!witty::parse_remote_request("list pane=abc", request, error));
    CHECK(!witty::parse_remote_request("list color=red", request, error));
    CHECK(!witty::parse_remote_request("send-text", request, error));
    CHECK(!witty::parse_remote_request("send-text text=bad\\q", request, error));
    CHECK(!witty::parse_remote_request("send-text text=end\\", request, error));
    CHECK(!witty::parse_remote_request("select-tab", request, error));
    CHECK(!witty::parse_remote_request("list text=x", request, error));
    CHECK(!witty::parse_remote_request(std::string(witty::kMaxRemoteLineBytes + 1, 'a'), request, error));
    return 0;
}

int test_new_commands_parse() {
    witty::RemoteRequest request;
    std::string error;
    CHECK(witty::parse_remote_request("ls", request, error) && request.command == witty::RemoteCommand::Ls);
    CHECK(witty::parse_remote_request("set-title index=2 text=my tab", request, error));
    CHECK(request.tab_index == 2 && request.text == "my tab");
    CHECK(witty::parse_remote_request("set-title text=", request, error) && request.text.empty());
    CHECK(witty::parse_remote_request("focus-pane pane=4", request, error) && request.pane_id == 4);
    CHECK(witty::parse_remote_request("close-tab", request, error) && request.tab_index == 0);
    CHECK(witty::parse_remote_request("resize-pane pane=2 axis=down amount=-10", request, error));
    CHECK(request.axis == witty::SplitDirection::Down && request.amount_percent == -10 && request.pane_id == 2);
    CHECK(witty::parse_remote_request("launch where=right text=dir\\r", request, error));
    CHECK(request.place == witty::LaunchPlace::Right && request.text == "dir\r");
    CHECK(witty::parse_remote_request("launch cwd=C:/My%20Dir text=dir", request, error));
    CHECK(request.cwd == "C:/My Dir" && request.text == "dir");
    CHECK(witty::parse_remote_request("get-text extent=all pane=1", request, error));
    CHECK(request.extent == witty::TextExtent::All);
    CHECK(witty::parse_remote_request("send-key keys=ctrl+c enter text=x", request, error));
    CHECK(request.keys == "ctrl+c enter text=x");
    return 0;
}

int test_new_commands_reject_bad_arguments() {
    witty::RemoteRequest request;
    std::string error;
    CHECK(!witty::parse_remote_request("focus-pane", request, error));
    CHECK(!witty::parse_remote_request("set-title index=1", request, error));
    CHECK(!witty::parse_remote_request("resize-pane axis=down", request, error));
    CHECK(!witty::parse_remote_request("resize-pane axis=up amount=5", request, error));
    CHECK(!witty::parse_remote_request("resize-pane axis=down amount=0", request, error));
    CHECK(!witty::parse_remote_request("resize-pane axis=down amount=95", request, error));
    CHECK(!witty::parse_remote_request("launch where=floating", request, error));
    CHECK(!witty::parse_remote_request("launch cwd=", request, error));
    CHECK(!witty::parse_remote_request("launch cwd=C:/a%zz", request, error));
    CHECK(!witty::parse_remote_request("new-tab cwd=C:/", request, error));
    CHECK(!witty::parse_remote_request("get-text extent=most", request, error));
    CHECK(!witty::parse_remote_request("send-key", request, error));
    CHECK(!witty::parse_remote_request("send-key keys=", request, error));
    CHECK(!witty::parse_remote_request("get-text index=1", request, error) && !error.empty());
    CHECK(!witty::parse_remote_request("close-tab pane=1", request, error));
    return 0;
}

int test_show_welcome_parses_and_takes_no_arguments() {
    witty::RemoteRequest request;
    std::string error;
    CHECK(witty::parse_remote_request("show-welcome", request, error));
    CHECK(request.command == witty::RemoteCommand::ShowWelcome);
    CHECK(!witty::parse_remote_request("show-welcome pane=1", request, error) && !error.empty());
    return 0;
}

int test_json_quote_escapes() {
    CHECK(witty::json_quote("a\"b\\c\n\r\t\x01") == "\"a\\\"b\\\\c\\n\\r\\t\\u0001\"");
    CHECK(witty::json_error_reply("no") == "{\"ok\":false,\"error\":\"no\"}");
    return 0;
}

}  // namespace

int main() {
    int failures = test_simple_commands_parse() + test_send_text_decodes_escapes_and_keeps_spaces() +
                   test_text_may_contain_key_like_words() + test_bad_requests_are_rejected_with_a_message() +
                   test_new_commands_parse() + test_new_commands_reject_bad_arguments() + test_show_welcome_parses_and_takes_no_arguments() +
                   test_json_quote_escapes();
    return failures == 0 ? 0 : 1;
}
