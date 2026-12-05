// MODULE: tests/ctl/icat_encoder_test
// RESPONSIBILITY: Test PNG size reading and the icat terminal output, including a round trip through the parser.
// DEPENDS ON: ctl/icat_encoder.h, vt/parser.h, vt/graphics/visible_placements.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "ctl/icat_encoder.h"
#include "vt/graphics/visible_placements.h"
#include "vt/parser.h"

namespace {

// Signature + IHDR header with the given size; enough for reading the size.
std::string png_header(unsigned width, unsigned height) {
    std::string bytes("\x89PNG\r\n\x1a\n\0\0\0\x0dIHDR", 16);
    for (unsigned value : {width, height}) {
        for (int shift = 24; shift >= 0; shift -= 8) {
            bytes += static_cast<char>((value >> shift) & 0xFF);
        }
    }
    return bytes;
}

int test_png_size_is_read_and_bad_headers_are_refused() {
    witty::PngSize size;
    CHECK(witty::read_png_size(png_header(300, 200), size));
    CHECK(size.width == 300 && size.height == 200);
    CHECK(!witty::read_png_size(png_header(0, 5), size));
    CHECK(!witty::read_png_size(png_header(70000, 5), size));
    CHECK(!witty::read_png_size("not a png at all, just text", size));
    CHECK(!witty::read_png_size("", size));
    return 0;
}

int test_rows_follow_the_aspect_ratio() {
    CHECK(witty::icat_rows({100, 100}, 10) == 5);
    CHECK(witty::icat_rows({200, 100}, 10) == 3);
    CHECK(witty::icat_rows({1000, 1}, 10) == 1);
    return 0;
}

int test_output_is_chunked_and_ends_with_line_feeds() {
    std::string png = png_header(100, 100) + std::string(6000, 'x');
    std::string output = witty::encode_icat(png, 10);
    const std::string expected_start = "\x1b]7777;a=T,f=100,q=2,c=10,r=5,m=1;";
    CHECK(output.compare(0, expected_start.size(), expected_start) == 0);
    CHECK(output.find("\x1b]7777;m=0;") != std::string::npos);
    CHECK(output.substr(output.size() - 5) == "\n\n\n\n\n");
    CHECK(witty::encode_icat("junk", 10).empty());
    CHECK(witty::encode_icat(png, 0).empty());
    return 0;
}

int test_a_terminal_receives_the_exact_bytes() {
    std::string png = png_header(2, 1) + "payload-bytes";
    witty::Screen screen{20, 6};
    std::string replies;
    witty::Parser parser{screen, [&replies](const std::string& text) { replies += text; }};
    parser.feed(witty::encode_icat(png, 4));
    CHECK(replies.empty());
    CHECK(witty::visible_placements(screen, 0).size() == 1);
    CHECK(screen.cursor_row() == 1);
    return 0;
}

int test_chunks_have_no_line_feeds_and_icat_adds_one_per_row() {
    std::string png = png_header(100, 100) + std::string(6000, 'x');
    std::string chunks = witty::encode_image_chunks(png, 10);
    CHECK(!chunks.empty() && chunks.find('\n') == std::string::npos);
    CHECK(witty::encode_icat(png, 10) == chunks + "\n\n\n\n\n");
    CHECK(witty::encode_image_chunks("junk", 10).empty());
    CHECK(witty::encode_image_chunks(png, 0).empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_png_size_is_read_and_bad_headers_are_refused() + test_rows_follow_the_aspect_ratio() +
                   test_output_is_chunked_and_ends_with_line_feeds() + test_a_terminal_receives_the_exact_bytes() +
                   test_chunks_have_no_line_feeds_and_icat_adds_one_per_row();
    return failures == 0 ? 0 : 1;
}
