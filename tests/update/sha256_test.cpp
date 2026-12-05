// MODULE: tests/update/sha256_test
// RESPONSIBILITY: Test sha256_hex against known values.
// DEPENDS ON: update/sha256.h
// EXPOSES: main
#include "check.h"
#include "update/sha256.h"

namespace {

int test_known_digests() {
    CHECK(witty::sha256_hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(witty::sha256_hex("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    return 0;
}

}  // namespace

int main() { return test_known_digests() == 0 ? 0 : 1; }
