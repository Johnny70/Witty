// MODULE: tests/remote/socket_paths_test
// RESPONSIBILITY: Test the naming of Unix sockets and the parsing of their file names.
// DEPENDS ON: remote/socket_paths.h
// EXPOSES: main
#include <stdlib.h>

#include "check.h"
#include "remote/socket_paths.h"

namespace {

int test_folder_follows_xdg_runtime_dir() {
    CHECK(setenv("XDG_RUNTIME_DIR", "/run/user/1000", 1) == 0);
    CHECK(witty::remote_socket_folder() == "/run/user/1000/witty");
    CHECK(witty::remote_socket_path(42) == "/run/user/1000/witty/witty-42.sock");
    return 0;
}

int test_folder_falls_back_to_tmp_for_missing_or_relative_runtime_dir() {
    CHECK(unsetenv("XDG_RUNTIME_DIR") == 0);
    CHECK(witty::remote_socket_folder().parent_path() == "/tmp");
    CHECK(witty::remote_socket_folder().filename().string().rfind("witty-", 0) == 0);
    CHECK(setenv("XDG_RUNTIME_DIR", "relative/dir", 1) == 0);
    CHECK(witty::remote_socket_folder().parent_path() == "/tmp");
    return 0;
}

int test_process_id_is_read_from_the_file_name() {
    CHECK(witty::process_id_of_socket_file("witty-1234.sock") == 1234UL);
    CHECK(!witty::process_id_of_socket_file("witty-.sock").has_value());
    CHECK(!witty::process_id_of_socket_file("witty-12a.sock").has_value());
    CHECK(!witty::process_id_of_socket_file("witty-12.sockx").has_value());
    CHECK(!witty::process_id_of_socket_file("other-12.sock").has_value());
    CHECK(!witty::process_id_of_socket_file("witty-99999999999999999999.sock").has_value());
    return 0;
}

}  // namespace

int main() {
    int failures = test_folder_follows_xdg_runtime_dir() +
                   test_folder_falls_back_to_tmp_for_missing_or_relative_runtime_dir() +
                   test_process_id_is_read_from_the_file_name();
    return failures == 0 ? 0 : 1;
}
