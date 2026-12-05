// MODULE: ctl/icat_encoder
// RESPONSIBILITY: Implementation of the icat encoding.
// DEPENDS ON: ctl/icat_encoder.h
// EXPOSES: see icat_encoder.h
#include "ctl/icat_encoder.h"

namespace witty {

namespace {

constexpr size_t kPngHeaderBytes = 24;
constexpr unsigned kMaxSide = 65535;
constexpr size_t kChunkChars = 4096;  // a multiple of 4, so every chunk is whole base64 groups
const char kPngSignature[] = "\x89PNG\r\n\x1a\n";
const char kBase64Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

unsigned big_endian_32(const std::string& bytes, size_t offset) {
    unsigned value = 0;
    for (size_t index = 0; index < 4; ++index) {
        value = (value << 8) | static_cast<unsigned char>(bytes[offset + index]);
    }
    return value;
}

std::string base64_encode(const std::string& bytes) {
    std::string text;
    for (size_t index = 0; index < bytes.size(); index += 3) {
        size_t left = bytes.size() - index;
        unsigned group = static_cast<unsigned char>(bytes[index]) << 16;
        group |= (left > 1 ? static_cast<unsigned char>(bytes[index + 1]) : 0) << 8;
        group |= left > 2 ? static_cast<unsigned char>(bytes[index + 2]) : 0;
        text += kBase64Alphabet[(group >> 18) & 63];
        text += kBase64Alphabet[(group >> 12) & 63];
        text += left > 1 ? kBase64Alphabet[(group >> 6) & 63] : '=';
        text += left > 2 ? kBase64Alphabet[group & 63] : '=';
    }
    return text;
}

}  // namespace

bool read_png_size(const std::string& bytes, PngSize& size) {
    if (bytes.size() < kPngHeaderBytes || bytes.compare(0, 8, kPngSignature, 8) != 0 ||
        bytes.compare(12, 4, "IHDR") != 0) {
        return false;
    }
    unsigned width = big_endian_32(bytes, 16);
    unsigned height = big_endian_32(bytes, 20);
    if (width == 0 || height == 0 || width > kMaxSide || height > kMaxSide) {
        return false;
    }
    size.width = width;
    size.height = height;
    return true;
}

int icat_rows(const PngSize& size, int columns) {
    // A cell is twice as high as wide: rows = columns * height / (2 * width), rounded, at least 1.
    unsigned long long numerator = static_cast<unsigned long long>(columns) * size.height;
    unsigned long long denominator = 2ULL * size.width;
    int rows = static_cast<int>((numerator + denominator / 2) / denominator);
    return rows < 1 ? 1 : rows;
}

std::string encode_image_chunks(const std::string& png_bytes, int columns) {
    PngSize size;
    if (columns <= 0 || !read_png_size(png_bytes, size)) {
        return "";
    }
    int rows = icat_rows(size, columns);
    std::string encoded = base64_encode(png_bytes);
    std::string output;
    for (size_t start = 0; start < encoded.size(); start += kChunkChars) {
        bool first = start == 0;
        bool last = start + kChunkChars >= encoded.size();
        std::string control = first ? "a=T,f=100,q=2,c=" + std::to_string(columns) + ",r=" + std::to_string(rows) + "," : "";
        control += last ? "m=0" : "m=1";
        output += "\x1b]7777;" + control + ";" + encoded.substr(start, kChunkChars) + "\x07";
    }
    return output;
}

std::string encode_icat(const std::string& png_bytes, int columns) {
    PngSize size;
    std::string chunks = encode_image_chunks(png_bytes, columns);
    if (chunks.empty() || !read_png_size(png_bytes, size)) {
        return "";
    }
    return chunks + std::string(static_cast<size_t>(icat_rows(size, columns)), '\n');
}

}  // namespace witty
