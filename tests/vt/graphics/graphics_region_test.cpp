// MODULE: tests/vt/graphics/graphics_region_test
// RESPONSIBILITY: Test that images move with their text when a scroll region, the alternate screen,
//                 insert/delete line or reverse index moves rows without pushing them into the scrollback.
// DEPENDS ON: vt/parser.h, vt/graphics/visible_placements.h
// EXPOSES: main
#include <string>
#include <vector>

#include "check.h"
#include "vt/graphics/visible_placements.h"
#include "vt/parser.h"

namespace {

const char* kTwoPixels = "/wAA/wD/AP8=";

struct Rig {
    witty::Screen screen{20, 6};
    witty::Parser parser{screen, [](const std::string&) {}};

    // 1-based row, like the CSI H sequence; the image is one cell high.
    void place_image_at_row(int image_id, int row) {
        parser.feed("\x1b[" + std::to_string(row) + ";1H");
        parser.feed("\x1b_Ga=T,f=32,s=2,v=1,q=1,i=" + std::to_string(image_id) + ";" + kTwoPixels + "\x1b\\");
    }
    void feed(const std::string& text) { parser.feed(text); }

    // Row (0-based, viewport) of the visible image with this id, or -100 when it is gone.
    int row_of(int image_id) const {
        for (const witty::VisiblePlacement& placement : witty::visible_placements(screen, 0)) {
            if (placement.image->id == image_id) {
                return placement.row;
            }
        }
        return -100;
    }
};

int test_scroll_region_moves_images_inside_it_only() {
    Rig rig;
    rig.place_image_at_row(1, 1);  // above the region
    rig.place_image_at_row(2, 4);  // inside rows 3..5
    rig.place_image_at_row(3, 6);  // below the region
    rig.feed("\x1b[3;5r");         // region = rows 3..5 (1-based)
    rig.feed("\x1b[5;1H\n");       // line feed on the region's last row scrolls the region up
    CHECK(rig.row_of(1) == 0 && rig.row_of(2) == 2 && rig.row_of(3) == 5);
    rig.feed("\n");
    CHECK(rig.row_of(2) == -100);  // scrolled out at the top of the region
    CHECK(rig.row_of(1) == 0 && rig.row_of(3) == 5);
    return 0;
}

int test_reverse_index_moves_images_down_until_they_leave_the_region() {
    Rig rig;
    rig.place_image_at_row(1, 4);
    rig.feed("\x1b[3;5r\x1b[3;1H\x1bM");  // reverse index on the region's first row scrolls down
    CHECK(rig.row_of(1) == 4);
    rig.feed("\x1bM");
    CHECK(rig.row_of(1) == -100);  // moved below the region
    return 0;
}

int test_alternate_screen_scrolling_moves_images() {
    Rig rig;
    rig.feed("\x1b[?1049h");
    rig.place_image_at_row(1, 6);
    rig.feed("\x1b[6;1H\n");
    CHECK(rig.row_of(1) == 4);
    rig.feed("\n\n\n\n\n");
    CHECK(rig.row_of(1) == -100);
    return 0;
}

int test_insert_and_delete_lines_move_images() {
    Rig rig;
    rig.place_image_at_row(1, 4);
    rig.feed("\x1b[2;1H\x1b[L");  // insert a line above the image
    CHECK(rig.row_of(1) == 4);
    rig.feed("\x1b[2;1H\x1b[M");  // delete it again
    CHECK(rig.row_of(1) == 3);
    rig.feed("\x1b[4;1H\x1b[M");  // delete the image's own line
    CHECK(rig.row_of(1) == -100);
    return 0;
}

int test_full_screen_scrolling_still_keeps_images_in_the_history() {
    Rig rig;
    rig.place_image_at_row(1, 1);
    rig.feed("\x1b[6;1H\n\n");
    CHECK(rig.row_of(1) == -100 || rig.row_of(1) == -2);  // above the viewport, kept in the history
    CHECK(witty::visible_placements(rig.screen, 2).size() == 1);
    rig.feed("\x1b[3;5r\x1b[5;1H\n");  // scrolling the region afterwards leaves the history image alone
    CHECK(witty::visible_placements(rig.screen, 2).size() == 1);
    return 0;
}

int test_region_that_pushes_lines_keeps_images_below_it_on_their_row() {
    Rig rig;
    rig.place_image_at_row(1, 6);  // below a region that starts at the top
    rig.feed("\x1b[1;4r\x1b[4;1H\n\n");  // two lines scroll out of the region into the scrollback
    CHECK(rig.screen.scrollback_lines() == 2);
    CHECK(rig.row_of(1) == 5);
    return 0;
}

}  // namespace

int main() {
    int failures = test_scroll_region_moves_images_inside_it_only() +
                   test_reverse_index_moves_images_down_until_they_leave_the_region() +
                   test_alternate_screen_scrolling_moves_images() + test_insert_and_delete_lines_move_images() +
                   test_full_screen_scrolling_still_keeps_images_in_the_history() +
                   test_region_that_pushes_lines_keeps_images_below_it_on_their_row();
    return failures == 0 ? 0 : 1;
}
