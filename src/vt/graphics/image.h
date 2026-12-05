// MODULE: vt/graphics/image
// RESPONSIBILITY: Data types for stored images and their placements on the screen.
// DEPENDS ON: standard library
// EXPOSES: ImageFormat, Image, Placement
#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace witty {

enum class ImageFormat { Rgba, Png };

struct Image {
    int id = 0;
    int width = 0;   // pixels
    int height = 0;
    ImageFormat format = ImageFormat::Rgba;
    std::string data;  // width*height*4 bytes (straight alpha) for Rgba, the file bytes for Png
};

// An image shown at a screen position. The row is a stable row identity
// (scrollback_pushed_total() + screen row at placement time), so it scrolls with the text.
struct Placement {
    std::shared_ptr<const Image> image;
    int placement_id = 0;           // 0 = anonymous
    std::int64_t anchor_row_id = 0;
    int column = 0;
    int columns = 1;                // size in cells
    int rows = 1;
    int offset_x = 0;               // pixel offset inside the first cell
    int offset_y = 0;
    int display_width = 0;          // size in pixels
    int display_height = 0;
    int source_x = 0;               // crop rectangle in image pixels
    int source_y = 0;
    int source_width = 0;
    int source_height = 0;
    int z_index = 0;
};

}  // namespace witty
