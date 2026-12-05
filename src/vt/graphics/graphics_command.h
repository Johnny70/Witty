// MODULE: vt/graphics/graphics_command
// RESPONSIBILITY: Parse the control data of one Kitty graphics protocol command.
// DEPENDS ON: standard library
// EXPOSES: GraphicsCommand, parse_graphics_command
#pragma once

#include <string>

namespace witty {

// Field names follow the protocol keys; defaults are the protocol defaults.
struct GraphicsCommand {
    char action = 't';           // a: t transmit, T transmit+display, p put, d delete, q query
    int format = 32;             // f: 24 RGB, 32 RGBA, 100 PNG
    char medium = 'd';           // t: d direct (the only supported medium)
    char compression = 0;        // o: 0 none, z zlib
    int image_id = 0;            // i
    int image_number = 0;        // I
    int placement_id = 0;        // p
    int width = 0;               // s: pixels of raw data
    int height = 0;              // v
    int more_chunks = 0;         // m
    int columns = 0;             // c: display size in cells, 0 = automatic
    int rows = 0;                // r
    int source_x = 0;            // x, y, w, h: crop rectangle in pixels, 0 width/height = all
    int source_y = 0;
    int source_width = 0;
    int source_height = 0;
    int cell_offset_x = 0;       // X, Y: pixel offset of the image inside its first cell
    int cell_offset_y = 0;
    int z_index = 0;             // z: below text when negative
    int cursor_policy = 0;       // C: 1 = do not move the cursor
    int quiet = 0;               // q: 1 suppress OK replies, 2 suppress all replies
    char delete_target = 'a';    // d
    std::string payload;         // base64 text after the ';'
};

// `body` is the text after "ESC _ G". Returns false and fills `error` for malformed input
// (missing '=', non-numeric value, value out of range, wrong key for a letter option).
// Unknown keys are ignored so newer clients keep working.
bool parse_graphics_command(const std::string& body, GraphicsCommand& command, std::string& error);

}  // namespace witty
