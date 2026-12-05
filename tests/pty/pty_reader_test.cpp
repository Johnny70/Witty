// MODULE: tests/pty/pty_reader_test
// RESPONSIBILITY: Test ByteQueue and that PtyReader reports closing for a pty that cannot read.
// DEPENDS ON: pty/pty.h, pty/pty_reader.h, pty/byte_queue.h
// EXPOSES: main
#include <atomic>
#include <memory>

#include "check.h"
#include "pty/pty.h"
#include "pty/pty_reader.h"

namespace {

int test_queue_take_all_empties() {
    witty::ByteQueue queue;
    queue.push("ab", 2);
    queue.push("c", 1);
    CHECK(queue.take_all() == "abc");
    CHECK(queue.take_all().empty());
    return 0;
}

int test_reader_reports_close_for_unstarted_pty() {
    std::unique_ptr<witty::Pty> pty_owner = witty::create_pty();
    witty::Pty& pty = *pty_owner;
    witty::ByteQueue queue;
    std::atomic<int> data_calls{0};
    std::atomic<int> closed_calls{0};
    {
        witty::PtyReader reader(pty, queue, [&] { ++data_calls; }, [&] { ++closed_calls; });
        reader.start();
        reader.join();
    }
    CHECK(data_calls == 0);
    CHECK(closed_calls == 1);
    CHECK(queue.take_all().empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_queue_take_all_empties() + test_reader_reports_close_for_unstarted_pty();
    return failures == 0 ? 0 : 1;
}
