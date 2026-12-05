// MODULE: tests/vt/graphics/fuzz_graphics_test
// RESPONSIBILITY: Feed hostile and random data to base64, inflate and the graphics command path.
// DEPENDS ON: vt/graphics/base64.h, vt/graphics/inflate.h, vt/graphics/visible_placements.h, vt/parser.h, fuzz_bytes.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "fuzz_bytes.h"
#include "vt/graphics/base64.h"
#include "vt/graphics/inflate.h"
#include "vt/graphics/visible_placements.h"
#include "vt/parser.h"

namespace {

const std::string kBase64Alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=";

int test_random_text_never_crashes_base64() {
    witty_test::FuzzBytes fuzz(777);
    for (int round = 0; round < 500; ++round) {
        std::string output;
        witty::decode_base64(fuzz.bytes(fuzz.below(300), kBase64Alphabet), output);
    }
    return 0;
}

int test_random_data_never_breaks_inflate_and_respects_the_limit() {
    witty_test::FuzzBytes fuzz(4242);
    const size_t limit = 1000;
    for (int round = 0; round < 1000; ++round) {
        std::string input = std::string("\x78\x9c", 2) + fuzz.bytes(fuzz.below(400));
        std::string output;
        std::string error;
        witty::zlib_inflate(input, limit, output, error);
        CHECK(output.size() <= limit);
    }
    return 0;
}

int test_random_graphics_commands_never_break_the_screen() {
    witty_test::FuzzBytes fuzz(2024);
    const std::string keys = "a=T,f=24,32,100,s=2,v=2,i=5,p=1,c=3,r=2,o=z,t=d,m=1,q=2,d=a,I=9,X=-1,x=999999,";
    for (int round = 0; round < 300; ++round) {
        witty::Screen screen(20, 6);
        witty::Parser parser(screen, [](const std::string&) {});
        for (int piece = 0; piece < 5; ++piece) {
            std::string control = fuzz.bytes(fuzz.below(60), keys);
            std::string payload = fuzz.bytes(fuzz.below(200), kBase64Alphabet);
            parser.feed("\x1b_G" + control + ";" + payload + "\x1b\\");
            parser.feed("\x1b]7777;" + control + ";" + payload + "\x07");
            CHECK(screen.cursor_column() >= 0 && screen.cursor_column() < screen.columns());
        }
        witty::visible_placements(screen, 0);
    }
    return 0;
}

int test_images_claiming_huge_sizes_are_refused() {
    witty::Screen screen(20, 6);
    witty::Parser parser(screen, [](const std::string&) {});
    for (int index = 1; index <= 50; ++index) {
        parser.feed("\x1b_Ga=t,f=32,s=40000,v=40000,i=" + std::to_string(index) + ";AAAA\x1b\\");
    }
    CHECK(screen.cursor_column() >= 0 && screen.cursor_column() < screen.columns());
    return 0;
}

}  // namespace

int main() {
    int failures = test_random_text_never_crashes_base64() + test_random_data_never_breaks_inflate_and_respects_the_limit() +
                   test_random_graphics_commands_never_break_the_screen() + test_images_claiming_huge_sizes_are_refused();
    return failures == 0 ? 0 : 1;
}
