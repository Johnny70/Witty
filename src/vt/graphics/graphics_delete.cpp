// MODULE: vt/graphics/graphics_delete
// RESPONSIBILITY: Implementation of delete_graphics.
// DEPENDS ON: vt/graphics/graphics_delete.h, vt/graphics/graphics_reply.h
// EXPOSES: see graphics_delete.h
#include "vt/graphics/graphics_delete.h"

#include <cctype>

#include "vt/graphics/graphics_reply.h"

namespace witty {

namespace {

// d=p (cell x,y), d=x (column x) and d=y (row y): x and y are 1-based screen positions.
void delete_at_position(Screen& screen, const GraphicsCommand& command, char target_letter) {
    int column = command.source_x - 1;
    std::int64_t row_id = screen.scrollback_pushed_total() + command.source_y - 1;
    bool by_column = target_letter == 'x';
    bool by_row = target_letter == 'y';
    screen.graphics().delete_placements_matching([&](const Placement& placement) {
        bool in_column = column >= placement.column && column < placement.column + placement.columns;
        bool in_row = row_id >= placement.anchor_row_id && row_id < placement.anchor_row_id + placement.rows;
        return by_column ? in_column : by_row ? in_row : in_column && in_row;
    });
}

}  // namespace

void delete_graphics(Screen& screen, const GraphicsCommand& command, const ReplySink& reply) {
    GraphicsState& state = screen.graphics();
    char target_letter = static_cast<char>(std::tolower(static_cast<unsigned char>(command.delete_target)));
    bool free_data = std::isupper(static_cast<unsigned char>(command.delete_target)) != 0;
    if (target_letter == 'a') {
        state.delete_all_placements();
    } else if (target_letter == 'i') {
        state.delete_placements_of_image(command.image_id, command.placement_id);
    } else if (target_letter == 'n') {
        state.delete_placements_of_image(state.image_id_for_number(command.image_number), command.placement_id);
    } else if (target_letter == 'c') {
        state.delete_placements_covering(screen.scrollback_pushed_total() + screen.cursor_row(),
                                         screen.cursor_column());
    } else if (target_letter == 'z') {
        state.delete_placements_with_z(command.z_index);
    } else if (target_letter == 'p' || target_letter == 'x' || target_letter == 'y') {
        delete_at_position(screen, command, target_letter);
    } else {
        fail(screen, reply, target_of(command), "EINVAL:unsupported delete target");
        return;
    }
    if (free_data) {
        state.free_unused_images();
    }
}

}  // namespace witty
