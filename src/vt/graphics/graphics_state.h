// MODULE: vt/graphics/graphics_state
// RESPONSIBILITY: The images and placements of one screen, with hard memory limits.
// DEPENDS ON: vt/graphics/image.h, vt/graphics/graphics_command.h
// EXPOSES: GraphicsState, PendingTransmission, limits
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "vt/graphics/graphics_command.h"
#include "vt/graphics/image.h"

namespace witty {

constexpr size_t kMaxImageBytes = 64u * 1024u * 1024u;       // one decoded image
constexpr size_t kMaxTotalImageBytes = 256u * 1024u * 1024u;  // all images of one screen
constexpr int kMaxImageSide = 10000;                          // pixels
constexpr size_t kMaxPlacements = 4096;
constexpr size_t kMaxStoredErrors = 16;

// A transmission that continues in later chunks (m=1).
struct PendingTransmission {
    bool active = false;
    GraphicsCommand first;
    std::string payload;  // base64 text collected so far
};

class GraphicsState {
public:
    // Stores `image`, replacing any image with the same id (and dropping its placements).
    // Returns false when it would exceed kMaxTotalImageBytes even after evicting images
    // that have no placement.
    bool store_image(const Image& image);
    std::shared_ptr<const Image> find_image(int image_id) const;
    // Image numbers (the I key) map to the id assigned for them.
    int image_id_for_number(int image_number) const;
    void remember_image_number(int image_number, int image_id);
    int allocate_image_id();

    // Replaces the placement with the same image and placement id (when the id is not 0).
    // Returns false when kMaxPlacements is reached.
    bool add_placement(const Placement& placement);
    const std::vector<Placement>& placements() const;

    void delete_all_placements();
    void delete_placements_of_image(int image_id, int placement_id);
    void delete_placements_covering(std::int64_t row_id, int column);
    void delete_placements_with_z(int z_index);
    void delete_placements_matching(const std::function<bool(const Placement&)>& matches);
    // Frees images that no placement uses.
    void free_unused_images();
    // Rows [top, bottom] of a screen with `screen_rows` rows moved by `move_rows` (negative = up).
    // `screen_top_row_id` is the row id of screen row 0 before the move and `pushed_lines` the
    // number of lines the move pushed into the scrollback (ids of screen rows grow by that much).
    // Placements inside the region move with their text, placements outside stay on their screen
    // row, and placements that leave the region without entering the scrollback are deleted.
    void move_region(std::int64_t screen_top_row_id, int screen_rows, int top, int bottom, int move_rows,
                     int pushed_lines);
    // Drops placements that scrolled completely out of the history.
    void prune(std::int64_t trimmed_row_total);

    PendingTransmission& pending();

    // Protocol errors are collected here so the host can log them (the vt layer does not log).
    // Only the first kMaxStoredErrors since the last take_errors() are kept.
    void record_error(const std::string& message);
    std::vector<std::string> take_errors();
    size_t image_bytes() const;

private:
    std::map<int, std::shared_ptr<const Image>> images_;
    std::map<int, int> number_to_id_;
    std::vector<Placement> placements_;
    PendingTransmission pending_;
    std::vector<std::string> errors_;
    size_t image_bytes_ = 0;
    int next_anonymous_id_ = 0x40000000;
};

}  // namespace witty
