// MODULE: vt/graphics/inflate_huffman
// RESPONSIBILITY: Deflate constants and canonical Huffman table construction.
// DEPENDS ON: (none)
// EXPOSES: kMaxBits, kMaxLiteralCodes, kMaxDistanceCodes, kFixedLiteralCodes, kLengthBase, kLengthExtra, kDistanceBase, kDistanceExtra, Huffman, build_huffman
#pragma once

namespace witty {

constexpr int kMaxBits = 15;
constexpr int kMaxLiteralCodes = 286;
constexpr int kMaxDistanceCodes = 30;
constexpr int kFixedLiteralCodes = 288;

extern const short kLengthBase[29];
extern const short kLengthExtra[29];
extern const short kDistanceBase[30];
extern const short kDistanceExtra[30];

struct Huffman {
    short count[kMaxBits + 1] = {};
    short symbol[kFixedLiteralCodes] = {};
};

// Returns 0 for a complete code, > 0 for an incomplete one, < 0 when over-subscribed.
int build_huffman(Huffman& table, const short* lengths, int symbol_count);

}  // namespace witty
