// MODULE: tests/vt/graphics/codec_test
// RESPONSIBILITY: Test base64 decoding, zlib inflation and graphics command parsing.
// DEPENDS ON: vt/graphics/base64.h, inflate.h, graphics_command.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/graphics/base64.h"
#include "vt/graphics/graphics_command.h"
#include "vt/graphics/inflate.h"

namespace {

int test_base64_valid_and_invalid() {
    std::string out;
    CHECK(witty::decode_base64("aGVsbG8=", out) && out == "hello");
    CHECK(witty::decode_base64("", out) && out.empty());
    CHECK(witty::decode_base64("aGVsbG8", out) && out == "hello");  // kitty clients may omit padding
    CHECK(!witty::decode_base64("aG!sbG8=", out));
    return 0;
}

int test_inflate_dynamic_and_fixed() {
    // zlib.compress(b"hello hello hello hello") from Python (fixed Huffman block).
    const std::string compressed("\x78\x9c\xcb\x48\xcd\xc9\xc9\x57\xc8\x40\x27\x01\x68\x03\x08\xb1", 16);
    std::string out;
    std::string error;
    CHECK(witty::zlib_inflate(compressed, 1000, out, error));
    CHECK(out == "hello hello hello hello");
    CHECK(!witty::zlib_inflate(compressed, 5, out, error));
    CHECK(out.empty());
    std::string corrupt = compressed;
    corrupt[corrupt.size() - 1] ^= 0x01;
    CHECK(!witty::zlib_inflate(corrupt, 1000, out, error));
    CHECK(!witty::zlib_inflate("abc", 1000, out, error));
    return 0;
}

int test_command_parses_keys() {
    witty::GraphicsCommand command;
    std::string error;
    CHECK(witty::parse_graphics_command("a=T,f=100,i=7,c=3,r=2,z=-1,q=2;QUJD", command, error));
    CHECK(command.action == 'T' && command.format == 100 && command.image_id == 7);
    CHECK(command.columns == 3 && command.rows == 2 && command.z_index == -1 && command.quiet == 2);
    CHECK(command.payload == "QUJD");
    CHECK(witty::parse_graphics_command("a=q,Z=5", command, error));
    return 0;
}

int test_command_rejects_malformed() {
    witty::GraphicsCommand command;
    std::string error;
    CHECK(!witty::parse_graphics_command("a=T,f", command, error));
    CHECK(!witty::parse_graphics_command("i=abc", command, error));
    CHECK(!witty::parse_graphics_command("a=TT", command, error));
    CHECK(!error.empty());
    return 0;
}

}  // namespace

int main() {
    int failures = 0;
    failures += test_base64_valid_and_invalid();
    failures += test_inflate_dynamic_and_fixed();
    failures += test_command_parses_keys();
    failures += test_command_rejects_malformed();
    return failures == 0 ? 0 : 1;
}
