// MODULE: vt/graphics/graphics_state
// RESPONSIBILITY: Implementation of GraphicsState.
// DEPENDS ON: vt/graphics/graphics_state.h
// EXPOSES: see graphics_state.h
#include "vt/graphics/graphics_state.h"

#include <algorithm>
#include <utility>

namespace witty {

bool GraphicsState::store_image(const Image& image) {
    if (image.data.size() > kMaxImageBytes) {
        return false;
    }
    delete_placements_of_image(image.id, 0);
    auto existing = images_.find(image.id);
    if (existing != images_.end()) {
        image_bytes_ -= existing->second->data.size();
        images_.erase(existing);
    }
    if (image_bytes_ + image.data.size() > kMaxTotalImageBytes) {
        free_unused_images();
    }
    if (image_bytes_ + image.data.size() > kMaxTotalImageBytes) {
        return false;
    }
    image_bytes_ += image.data.size();
    images_[image.id] = std::make_shared<const Image>(image);
    return true;
}

std::shared_ptr<const Image> GraphicsState::find_image(int image_id) const {
    auto found = images_.find(image_id);
    return found == images_.end() ? nullptr : found->second;
}

int GraphicsState::image_id_for_number(int image_number) const {
    auto found = number_to_id_.find(image_number);
    return found == number_to_id_.end() ? 0 : found->second;
}

void GraphicsState::remember_image_number(int image_number, int image_id) {
    number_to_id_[image_number] = image_id;
}

int GraphicsState::allocate_image_id() { return next_anonymous_id_++; }

bool GraphicsState::add_placement(const Placement& placement) {
    if (placement.placement_id != 0) {
        placements_.erase(
            std::remove_if(placements_.begin(), placements_.end(),
                           [&](const Placement& other) {
                               return other.placement_id == placement.placement_id &&
                                      other.image->id == placement.image->id;
                           }),
            placements_.end());
    }
    if (placements_.size() >= kMaxPlacements) {
        return false;
    }
    placements_.push_back(placement);
    return true;
}

const std::vector<Placement>& GraphicsState::placements() const { return placements_; }

void GraphicsState::delete_all_placements() { placements_.clear(); }

void GraphicsState::delete_placements_of_image(int image_id, int placement_id) {
    placements_.erase(std::remove_if(placements_.begin(), placements_.end(),
                                     [&](const Placement& placement) {
                                         return placement.image->id == image_id &&
                                                (placement_id == 0 || placement.placement_id == placement_id);
                                     }),
                      placements_.end());
}

void GraphicsState::delete_placements_covering(std::int64_t row_id, int column) {
    placements_.erase(std::remove_if(placements_.begin(), placements_.end(),
                                     [&](const Placement& placement) {
                                         return row_id >= placement.anchor_row_id &&
                                                row_id < placement.anchor_row_id + placement.rows &&
                                                column >= placement.column &&
                                                column < placement.column + placement.columns;
                                     }),
                      placements_.end());
}

void GraphicsState::delete_placements_with_z(int z_index) {
    placements_.erase(std::remove_if(placements_.begin(), placements_.end(),
                                     [&](const Placement& placement) { return placement.z_index == z_index; }),
                      placements_.end());
}

void GraphicsState::delete_placements_matching(const std::function<bool(const Placement&)>& matches) {
    placements_.erase(std::remove_if(placements_.begin(), placements_.end(), matches), placements_.end());
}

void GraphicsState::free_unused_images() {
    for (auto image = images_.begin(); image != images_.end();) {
        int id = image->first;
        bool used = std::any_of(placements_.begin(), placements_.end(),
                                [&](const Placement& placement) { return placement.image->id == id; });
        if (used) {
            ++image;
        } else {
            image_bytes_ -= image->second->data.size();
            image = images_.erase(image);
        }
    }
}

void GraphicsState::move_region(std::int64_t screen_top_row_id, int screen_rows, int top, int bottom,
                                int move_rows, int pushed_lines) {
    auto leaves_the_screen = [&](Placement& placement) {
        std::int64_t row = placement.anchor_row_id - screen_top_row_id;
        bool on_screen = row >= 0 && row < screen_rows;
        bool in_region = on_screen && row >= top && row <= bottom;
        if (!in_region) {
            placement.anchor_row_id += on_screen ? pushed_lines : 0;
            return false;
        }
        std::int64_t moved_row = row + move_rows;
        bool left_above = move_rows < 0 && pushed_lines == 0 && moved_row + placement.rows <= top;
        bool left_below = move_rows > 0 && moved_row > bottom;
        placement.anchor_row_id += pushed_lines + move_rows;
        return left_above || left_below;
    };
    placements_.erase(std::remove_if(placements_.begin(), placements_.end(), leaves_the_screen), placements_.end());
}

void GraphicsState::prune(std::int64_t trimmed_row_total) {
    placements_.erase(std::remove_if(placements_.begin(), placements_.end(),
                                     [&](const Placement& placement) {
                                         return placement.anchor_row_id + placement.rows <= trimmed_row_total;
                                     }),
                      placements_.end());
}

PendingTransmission& GraphicsState::pending() { return pending_; }

void GraphicsState::record_error(const std::string& message) {
    if (errors_.size() < kMaxStoredErrors) {
        errors_.push_back(message);
    }
}

std::vector<std::string> GraphicsState::take_errors() {
    std::vector<std::string> taken;
    taken.swap(errors_);
    return taken;
}

size_t GraphicsState::image_bytes() const { return image_bytes_; }

}  // namespace witty
