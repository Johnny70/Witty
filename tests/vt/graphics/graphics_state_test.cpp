// MODULE: tests/vt/graphics/graphics_state_test
// RESPONSIBILITY: Test image storage, placement limits, deletion helpers and the error list.
// DEPENDS ON: vt/graphics/graphics_state.h
// EXPOSES: main
#include <memory>
#include <string>

#include "check.h"
#include "vt/graphics/graphics_state.h"

namespace {

witty::Image make_image(int id, size_t bytes) {
    witty::Image image;
    image.id = id;
    image.width = 1;
    image.height = 1;
    image.data = std::string(bytes, 'x');
    return image;
}

witty::Placement make_placement(const witty::GraphicsState& state, int image_id, int placement_id,
                                std::int64_t row_id, int column, int z_index) {
    witty::Placement placement;
    placement.image = state.find_image(image_id);
    placement.placement_id = placement_id;
    placement.anchor_row_id = row_id;
    placement.column = column;
    placement.columns = 2;
    placement.rows = 2;
    placement.z_index = z_index;
    return placement;
}

int test_store_replace_and_find() {
    witty::GraphicsState state;
    CHECK(state.store_image(make_image(1, 100)));
    CHECK(state.find_image(1) != nullptr && state.find_image(2) == nullptr);
    CHECK(state.store_image(make_image(1, 40)));
    CHECK(state.image_bytes() == 40);
    return 0;
}

int test_storing_an_image_drops_its_old_placements() {
    witty::GraphicsState state;
    CHECK(state.store_image(make_image(1, 4)));
    CHECK(state.add_placement(make_placement(state, 1, 0, 0, 0, 0)));
    CHECK(state.store_image(make_image(1, 4)));
    CHECK(state.placements().empty());
    return 0;
}

int test_size_limits() {
    witty::GraphicsState state;
    CHECK(!state.store_image(make_image(1, witty::kMaxImageBytes + 1)));
    for (int id = 1; id <= 4; ++id) {
        CHECK(state.store_image(make_image(id, witty::kMaxImageBytes)));  // 4 x 64 MiB = the total limit
    }
    CHECK(state.add_placement(make_placement(state, 1, 0, 0, 0, 0)));
    CHECK(state.store_image(make_image(5, 1024)));  // evicts the images without a placement
    CHECK(state.find_image(1) != nullptr && state.find_image(2) == nullptr);
    return 0;
}

int test_total_limit_fails_when_every_image_is_in_use() {
    witty::GraphicsState state;
    for (int id = 1; id <= 4; ++id) {
        CHECK(state.store_image(make_image(id, witty::kMaxImageBytes)));
        CHECK(state.add_placement(make_placement(state, id, 0, id, 0, 0)));
    }
    CHECK(!state.store_image(make_image(5, 1024)));
    return 0;
}

int test_placement_replace_by_id_and_limit() {
    witty::GraphicsState state;
    CHECK(state.store_image(make_image(1, 4)));
    CHECK(state.add_placement(make_placement(state, 1, 7, 0, 0, 0)));
    CHECK(state.add_placement(make_placement(state, 1, 7, 5, 3, 0)));
    CHECK(state.placements().size() == 1 && state.placements()[0].anchor_row_id == 5);
    for (size_t count = 1; count < witty::kMaxPlacements; ++count) {
        CHECK(state.add_placement(make_placement(state, 1, 0, 0, 0, 0)));
    }
    CHECK(!state.add_placement(make_placement(state, 1, 0, 0, 0, 0)));
    return 0;
}

int test_delete_helpers() {
    witty::GraphicsState state;
    CHECK(state.store_image(make_image(1, 4)) && state.store_image(make_image(2, 4)));
    CHECK(state.add_placement(make_placement(state, 1, 1, 10, 0, -1)));
    CHECK(state.add_placement(make_placement(state, 1, 2, 20, 0, 0)));
    CHECK(state.add_placement(make_placement(state, 2, 0, 30, 5, 0)));
    state.delete_placements_with_z(-1);
    CHECK(state.placements().size() == 2);
    state.delete_placements_covering(31, 6);  // inside the 2x2 cells of the image 2 placement
    CHECK(state.placements().size() == 1 && state.placements()[0].image->id == 1);
    state.delete_placements_of_image(1, 99);  // no such placement id
    CHECK(state.placements().size() == 1);
    state.delete_placements_of_image(1, 0);   // 0 = every placement of the image
    CHECK(state.placements().empty());
    state.free_unused_images();
    CHECK(state.find_image(1) == nullptr && state.image_bytes() == 0);
    return 0;
}

int test_prune_and_delete_all() {
    witty::GraphicsState state;
    CHECK(state.store_image(make_image(1, 4)));
    CHECK(state.add_placement(make_placement(state, 1, 0, 1, 0, 0)));  // rows 1..2
    CHECK(state.add_placement(make_placement(state, 1, 0, 9, 0, 0)));
    state.prune(3);  // the first placement ended at row 3 and is gone
    CHECK(state.placements().size() == 1 && state.placements()[0].anchor_row_id == 9);
    state.delete_all_placements();
    CHECK(state.placements().empty());
    return 0;
}

int test_numbers_ids_and_errors() {
    witty::GraphicsState state;
    CHECK(state.image_id_for_number(3) == 0);
    state.remember_image_number(3, 42);
    CHECK(state.image_id_for_number(3) == 42);
    int first = state.allocate_image_id();
    CHECK(state.allocate_image_id() == first + 1);
    for (size_t count = 0; count < witty::kMaxStoredErrors + 5; ++count) {
        state.record_error("EINVAL:test");
    }
    CHECK(state.take_errors().size() == witty::kMaxStoredErrors);
    CHECK(state.take_errors().empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_store_replace_and_find() + test_storing_an_image_drops_its_old_placements() +
                   test_size_limits() + test_total_limit_fails_when_every_image_is_in_use() +
                   test_placement_replace_by_id_and_limit() + test_delete_helpers() +
                   test_prune_and_delete_all() + test_numbers_ids_and_errors();
    return failures == 0 ? 0 : 1;
}
