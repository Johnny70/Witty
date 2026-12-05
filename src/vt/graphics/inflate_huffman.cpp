// MODULE: vt/graphics/inflate_huffman
// RESPONSIBILITY: Implementation of the deflate tables and build_huffman.
// DEPENDS ON: vt/graphics/inflate_huffman.h
// EXPOSES: see inflate_huffman.h
#include "vt/graphics/inflate_huffman.h"

namespace witty {

const short kLengthBase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                               31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
const short kLengthExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
const short kDistanceBase[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,
                                 33,  49,  65,  97,  129, 193,  257,  385,  513,  769,
                                 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
const short kDistanceExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                  6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};


int build_huffman(Huffman& table, const short* lengths, int symbol_count) {
    for (short& entry : table.count) entry = 0;
    for (int symbol = 0; symbol < symbol_count; ++symbol) ++table.count[lengths[symbol]];
    if (table.count[0] == symbol_count) return 0;
    int left = 1;
    for (int length = 1; length <= kMaxBits; ++length) {
        left = (left << 1) - table.count[length];
        if (left < 0) return left;
    }
    short offsets[kMaxBits + 1] = {};
    for (int length = 1; length < kMaxBits; ++length) {
        offsets[length + 1] = static_cast<short>(offsets[length] + table.count[length]);
    }
    for (int symbol = 0; symbol < symbol_count; ++symbol) {
        if (lengths[symbol] != 0) table.symbol[offsets[lengths[symbol]]++] = static_cast<short>(symbol);
    }
    return left;
}


}  // namespace witty
