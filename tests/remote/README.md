# tests/remote

**Responsibility:** Tests for `src/remote`.

**Contents:** `pipe_security_test.cpp` (the pipe rule has one protected entry: the current user), `remote_request_test.cpp` (parsing, escapes, JSON), `pipe_server_test.cpp` (mailbox timeout, a silent client not blocking others, six clients at once, real named pipe round trips with a fake UI thread, hang-up client).

**Allowed dependencies:** `src/remote`, `tests/check.h`.
