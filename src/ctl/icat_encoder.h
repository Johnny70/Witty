// MODULE: ctl/icat_encoder
// RESPONSIBILITY: Turn PNG file bytes into the terminal text that shows the image (wittyctl icat).
// DEPENDS ON: standard library
// EXPOSES: read_png_size, encode_icat, encode_image_chunks
#pragma once

#include <string>

namespace witty {

struct PngSize {
    unsigned width = 0;
    unsigned height = 0;
};

// Reads the size from the PNG signature and IHDR chunk. False when `bytes` is not a PNG header
// or a side is 0 or larger than 65535.
bool read_png_size(const std::string& bytes, PngSize& size);

// Output for the terminal: the image as OSC 7777 graphics chunks (a=T, f=100, base64 in pieces of
// at most 4096 characters, placed over `columns` x rows cells) followed by one line feed per row
// so the cursor ends below the image (the OSC form never moves the cursor). Cells are assumed to
// be twice as high as wide. `columns` must be > 0. Returns "" when `png_bytes` is not a PNG.
std::string encode_icat(const std::string& png_bytes, int columns);

// The same graphics chunks as encode_icat, without the line feeds: the cursor stays where it was, so
// text can be printed over the cells next to the image. "" when `png_bytes` is not a PNG or `columns` <= 0.
std::string encode_image_chunks(const std::string& png_bytes, int columns);

// Rows an image of `size` covers when shown `columns` wide.
int icat_rows(const PngSize& size, int columns);

}  // namespace witty
