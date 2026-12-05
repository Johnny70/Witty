// MODULE: tests/vt/hyperlinks_test
// RESPONSIBILITY: Test the bounded hyperlink table.
// DEPENDS ON: vt/hyperlinks.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/hyperlinks.h"

namespace {

int test_same_target_and_id_share_an_id() {
    witty::HyperlinkTable table;
    std::uint32_t first = table.intern("https://a.test", "");
    CHECK(first == 1);
    CHECK(table.intern("https://a.test", "") == first);
    CHECK(table.intern("https://a.test", "x") != first);
    CHECK(table.intern("https://b.test", "") != first);
    CHECK(table.uri(first) == "https://a.test");
    return 0;
}

int test_rejected_targets_return_zero() {
    witty::HyperlinkTable table;
    CHECK(table.intern("", "") == 0);
    CHECK(table.intern("a\nb", "") == 0);
    CHECK(table.intern(std::string(witty::kMaxHyperlinkBytes + 1, 'a'), "") == 0);
    CHECK(table.intern(std::string(witty::kMaxHyperlinkBytes, 'a'), "") != 0);
    return 0;
}

int test_unknown_ids_have_no_uri() {
    witty::HyperlinkTable table;
    CHECK(table.uri(0).empty() && table.uri(1).empty() && table.uri(99).empty());
    return 0;
}

int test_table_is_bounded_and_keeps_existing_links() {
    witty::HyperlinkTable table;
    std::uint32_t first = table.intern("u0", "");
    for (size_t index = 1; index < witty::kMaxHyperlinks; ++index) {
        CHECK(table.intern("u" + std::to_string(index), "") != 0);
    }
    CHECK(table.intern("one-too-many", "") == 0);
    CHECK(table.intern("u0", "") == first);
    return 0;
}

}  // namespace

int main() {
    int failures = test_same_target_and_id_share_an_id() + test_rejected_targets_return_zero() +
                   test_unknown_ids_have_no_uri() + test_table_is_bounded_and_keeps_existing_links();
    return failures == 0 ? 0 : 1;
}
