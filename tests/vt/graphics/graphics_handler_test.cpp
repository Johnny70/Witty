// MODULE: tests/vt/graphics/graphics_handler_test
// RESPONSIBILITY: Test Kitty graphics commands end to end through the Parser and Screen.
// DEPENDS ON: vt/parser.h, vt/graphics/visible_placements.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/graphics/visible_placements.h"
#include "vt/parser.h"

namespace {

// 2x1 RGBA image: red, green  (base64 of FF0000FF 00FF00FF)
const char* kTwoPixels = "/wAA/wD/AP8=";

std::string apc(const std::string& body) { return "\x1b_G" + body + "\x1b\\"; }

struct Rig {
    witty::Screen screen{20, 5};
    std::string replies;
    witty::Parser parser{screen, [this](const std::string& text) { replies += text; }};
};

int test_transmit_and_display_places_image() {
    Rig rig;
    rig.parser.feed(apc(std::string("a=T,f=32,s=2,v=1,i=5;") + kTwoPixels));
    CHECK(rig.replies == "\x1b_Gi=5;OK\x1b\\");
    std::vector<witty::VisiblePlacement> visible = witty::visible_placements(rig.screen, 0);
    CHECK(visible.size() == 1);
    CHECK(visible[0].image->id == 5 && visible[0].row == 0 && visible[0].column == 0);
    CHECK(visible[0].display_width == 2 && visible[0].display_height == 1);
    return 0;
}

int test_chunked_transmission() {
    Rig rig;
    rig.parser.feed(apc("a=T,f=32,s=2,v=1,i=6,m=1;/wAA/wD/"));
    CHECK(rig.replies.empty());
    rig.parser.feed(apc("m=0;AP8="));
    CHECK(rig.replies == "\x1b_Gi=6;OK\x1b\\");
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    return 0;
}

int test_quiet_and_errors() {
    Rig rig;
    rig.parser.feed(apc(std::string("a=T,f=32,s=2,v=1,i=5,q=1;") + kTwoPixels));
    CHECK(rig.replies.empty());
    rig.parser.feed(apc("a=T,f=32,s=2,v=1,i=8;AAAA"));  // too little data
    CHECK(rig.replies.find("i=8;") != std::string::npos && rig.replies.find("OK") == std::string::npos);
    CHECK(!rig.screen.graphics().take_errors().empty());
    return 0;
}

int test_file_medium_is_rejected() {
    Rig rig;
    rig.parser.feed(apc("a=T,t=f,f=100,i=9;L2V0Yy9wYXNzd2Q="));
    CHECK(rig.replies.find("i=9;") != std::string::npos && rig.replies.find("OK") == std::string::npos);
    CHECK(witty::visible_placements(rig.screen, 0).empty());
    return 0;
}

// A 2x1 PNG header (signature + IHDR); the renderer decodes the rest, the vt layer only checks the header.
std::string png_header() {
    std::string bytes("\x89PNG\r\n\x1a\n\0\0\0\x0dIHDR\0\0\0\x02\0\0\0\x01", 24);
    return bytes;
}

int test_file_medium_goes_through_the_host_reader() {
    Rig rig;
    std::string seen_path;
    bool seen_delete = false;
    rig.screen.set_graphics_file_reader(
        [&](const std::string& path, bool delete_after, std::string& bytes, std::string&) {
            seen_path = path;
            seen_delete = delete_after;
            bytes = png_header();
            return true;
        });
    rig.parser.feed(apc("a=T,t=t,f=100,i=9,q=1;L2E="));  // base64 of "/a"
    CHECK(seen_path == "/a" && seen_delete);
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    rig.parser.feed(apc("a=t,t=f,f=100,i=10,q=1;L2E="));
    CHECK(seen_path == "/a" && !seen_delete);
    return 0;
}

int test_file_medium_refusals_are_reported() {
    Rig rig;
    rig.screen.set_graphics_file_reader([](const std::string&, bool, std::string&, std::string& error) {
        error = "EPERM:path not allowed";
        return false;
    });
    rig.parser.feed(apc("a=T,t=f,f=100,i=9;L2E="));
    CHECK(rig.replies.find("EPERM:path not allowed") != std::string::npos);
    CHECK(witty::visible_placements(rig.screen, 0).empty());
    rig.replies.clear();
    rig.parser.feed(apc("a=T,t=f,f=100,i=9;!!!"));
    CHECK(rig.replies.find("EINVAL") != std::string::npos);
    rig.replies.clear();
    rig.parser.feed(apc("a=T,t=f,f=100,i=9,m=1;L2E="));
    CHECK(rig.replies.find("cannot be sent in chunks") != std::string::npos);
    return 0;
}

int test_delete_by_position() {
    Rig rig;
    rig.parser.feed(apc(std::string("a=T,f=32,s=2,v=1,i=5,c=3,r=1,C=1,q=1;") + kTwoPixels));
    rig.parser.feed("\x1b[3;1H");
    rig.parser.feed(apc(std::string("a=T,f=32,s=2,v=1,i=6,c=3,r=1,C=1,q=1;") + kTwoPixels));
    CHECK(witty::visible_placements(rig.screen, 0).size() == 2);
    rig.parser.feed(apc("a=d,d=p,x=2,y=3"));
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    rig.parser.feed(apc("a=d,d=y,y=2"));
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    rig.parser.feed(apc("a=d,d=x,x=3"));
    CHECK(witty::visible_placements(rig.screen, 0).empty());
    return 0;
}

int test_put_delete_and_query() {
    Rig rig;
    rig.parser.feed(apc(std::string("a=t,f=32,s=2,v=1,i=5,q=1;") + kTwoPixels));
    CHECK(witty::visible_placements(rig.screen, 0).empty());
    rig.parser.feed(apc("a=p,i=5,p=1,q=1"));
    rig.parser.feed(apc("a=p,i=5,p=2,q=1"));
    CHECK(witty::visible_placements(rig.screen, 0).size() == 2);
    rig.parser.feed(apc("a=d,d=i,i=5,p=1"));
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    rig.parser.feed(apc("a=d,d=a"));
    CHECK(witty::visible_placements(rig.screen, 0).empty());
    rig.parser.feed(apc(std::string("a=q,f=32,s=2,v=1,i=31;") + kTwoPixels));
    CHECK(rig.replies == "\x1b_Gi=31;OK\x1b\\");
    return 0;
}

int test_cursor_moves_below_image_and_bel_terminator() {
    Rig rig;
    rig.parser.feed(std::string("\x1b_Ga=T,f=32,s=2,v=1,i=5,r=2,c=1,q=1;") + kTwoPixels + "\x07");
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    CHECK(rig.screen.cursor_row() == 1 && rig.screen.cursor_column() == 1);  // last image row, right of image
    return 0;
}

int test_image_scrolls_with_text() {
    Rig rig;
    rig.parser.feed(apc(std::string("a=T,f=32,s=2,v=1,i=5,q=1,C=1;") + kTwoPixels));
    rig.parser.feed("\r\n\r\n\r\n\r\n\r\n\r\n");
    CHECK(witty::visible_placements(rig.screen, 0).empty());
    CHECK(witty::visible_placements(rig.screen, 2).size() == 1);
    return 0;
}

int test_osc_7777_carries_the_same_command() {
    Rig rig;
    rig.parser.feed(std::string("]7777;a=T,f=32,s=2,v=1,i=5;") + kTwoPixels + "");
    CHECK(rig.replies == "_Gi=5;OK\\");
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    rig.parser.feed(std::string("]7777;a=T,f=32,s=2,v=1,i=6,r=3,q=1;") + kTwoPixels + "");
    CHECK(rig.screen.cursor_row() == 0 && rig.screen.cursor_column() == 0);  // ConPTY owns the cursor
    return 0;
}

int test_other_osc_strings_are_ignored() {
    Rig rig;
    rig.parser.feed("]0;titleok");
    CHECK(rig.replies.empty() && rig.screen.cell_at(0, 0).codepoint == U'o');
    CHECK(rig.screen.graphics().take_errors().empty());
    return 0;
}

}  // namespace

int main() {
    int failures = 0;
    failures += test_transmit_and_display_places_image();
    failures += test_chunked_transmission();
    failures += test_quiet_and_errors();
    failures += test_file_medium_is_rejected();
    failures += test_file_medium_goes_through_the_host_reader();
    failures += test_file_medium_refusals_are_reported();
    failures += test_delete_by_position();
    failures += test_put_delete_and_query();
    failures += test_cursor_moves_below_image_and_bel_terminator();
    failures += test_image_scrolls_with_text();
    failures += test_osc_7777_carries_the_same_command();
    failures += test_other_osc_strings_are_ignored();
    return failures == 0 ? 0 : 1;
}
