// MODULE: tests/vt/parser_graphics_test
// RESPONSIBILITY: Test how the Parser collects APC and OSC 7777 strings for the graphics handler.
// DEPENDS ON: vt/parser.h, vt/graphics/visible_placements.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/graphics/visible_placements.h"
#include "vt/parser.h"

namespace {

const char* kTwoPixelsCommand = "a=T,f=32,s=2,v=1,i=5;/wAA/wD/AP8=";

struct Rig {
    witty::Screen screen{20, 5};
    std::string replies;
    witty::Parser parser{screen, [this](const std::string& text) { replies += text; }};
};

int test_apc_may_end_with_bel() {
    Rig rig;
    rig.parser.feed(std::string("\x1b_G") + kTwoPixelsCommand + "\x07");
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    return 0;
}

int test_apc_split_across_feeds() {
    Rig rig;
    rig.parser.feed("\x1b_Ga=T,f=32,s=2,v=1,i=5;/wAA");
    CHECK(witty::visible_placements(rig.screen, 0).empty());
    rig.parser.feed("/wD/AP8=\x1b");
    rig.parser.feed("\\");
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    return 0;
}

int test_osc_7777_places_the_image_without_moving_the_cursor() {
    Rig rig;
    rig.parser.feed("ab");
    rig.parser.feed(std::string("\x1b]7777;") + kTwoPixelsCommand + "\x07");
    CHECK(witty::visible_placements(rig.screen, 0).size() == 1);
    CHECK(rig.screen.cursor_row() == 0 && rig.screen.cursor_column() == 2);
    rig.parser.feed("c");
    CHECK(rig.screen.cell_at(2, 0).codepoint == U'c');
    return 0;
}

int test_other_osc_strings_are_ignored() {
    Rig rig;
    rig.parser.feed("\x1b]0;window title\x07x");
    CHECK(rig.screen.cell_at(0, 0).codepoint == U'x');
    CHECK(rig.screen.graphics().placements().empty() && rig.screen.graphics().take_errors().empty());
    return 0;
}

int test_command_larger_than_the_limit_is_refused_and_parsing_continues() {
    Rig rig;
    std::string huge = "\x1b_Ga=T,f=32,s=2,v=1,i=5;" + std::string(9u * 1024u * 1024u, 'A') + "\x1b\\";
    rig.parser.feed(huge);
    CHECK(witty::visible_placements(rig.screen, 0).empty());
    std::vector<std::string> errors = rig.screen.graphics().take_errors();
    CHECK(!errors.empty() && errors[0].find("EFBIG") == 0);
    rig.parser.feed("z");
    CHECK(rig.screen.cell_at(0, 0).codepoint == U'z');
    return 0;
}

}  // namespace

int main() {
    int failures = test_apc_may_end_with_bel() + test_apc_split_across_feeds() +
                   test_osc_7777_places_the_image_without_moving_the_cursor() +
                   test_other_osc_strings_are_ignored() +
                   test_command_larger_than_the_limit_is_refused_and_parsing_continues();
    return failures == 0 ? 0 : 1;
}
