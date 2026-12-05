// MODULE: tests/pty/shell_locator_posix_test
// RESPONSIBILITY: Test the Linux shell lookup ($SHELL, fallback /bin/sh).
// DEPENDS ON: pty/shell_locator.h
// EXPOSES: main
#include <stdlib.h>

#include <string>

#include "check.h"
#include "pty/shell_locator.h"

namespace {

int test_first_existing_file_skips_missing_entries() {
    CHECK(witty::first_existing_file({L"/witty_test_missing/none", L"/bin/sh"}) == L"/bin/sh");
    CHECK(witty::first_existing_file({}).empty());
    CHECK(witty::first_existing_file({L"/witty_test_missing/none"}).empty());
    CHECK(witty::first_existing_file({L"/tmp"}).empty());  // a directory is not a file
    return 0;
}

int test_shell_variable_is_used_when_it_is_an_executable() {
    CHECK(setenv("SHELL", "/bin/sh", 1) == 0);
    CHECK(witty::find_default_shell_command() == L"/bin/sh");
    return 0;
}

int test_bad_shell_variable_falls_back_to_bin_sh() {
    CHECK(setenv("SHELL", "relative/shell", 1) == 0);
    CHECK(witty::find_default_shell_command() == L"/bin/sh");
    CHECK(setenv("SHELL", "/witty_test_missing/shell", 1) == 0);
    CHECK(witty::find_default_shell_command() == L"/bin/sh");
    CHECK(unsetenv("SHELL") == 0);
    CHECK(witty::find_default_shell_command() == L"/bin/sh");
    return 0;
}

}  // namespace

int main() {
    int failures = test_first_existing_file_skips_missing_entries() + test_shell_variable_is_used_when_it_is_an_executable() +
                   test_bad_shell_variable_falls_back_to_bin_sh();
    return failures == 0 ? 0 : 1;
}
