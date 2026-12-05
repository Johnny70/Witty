// MODULE: vt/graphics/inflate_raw
// RESPONSIBILITY: Decode a raw deflate stream (stored, fixed and dynamic Huffman blocks).
// DEPENDS ON: vt/graphics/inflate_raw.h, vt/graphics/inflate_huffman.h
// EXPOSES: see inflate_raw.h
#include "vt/graphics/inflate_raw.h"

#include <cstdint>

#include "vt/graphics/inflate_bit_reader.h"
#include "vt/graphics/inflate_huffman.h"

namespace witty {

namespace {

class Inflater {
public:
    Inflater(const std::string& input, size_t start, size_t max_output, std::string& output)
        : reader_(input, start), max_output_(max_output), output_(output) {}

    bool run(std::string& error) {
        int last = 0;
        do {
            last = reader_.bits(1);
            int type = reader_.bits(2);
            bool ok = type == 0   ? stored_block()
                      : type == 1 ? fixed_block()
                      : type == 2 ? dynamic_block()
                                  : reader_.fail("bad block type");
            if (!ok || reader_.failed()) {
                error = reader_.error().empty() ? "corrupt deflate data" : reader_.error();
                return false;
            }
        } while (last == 0);
        return true;
    }

    size_t position() const { return reader_.position(); }

private:
    bool stored_block() {
        reader_.align_to_byte();
        if (reader_.position() + 4 > reader_.input().size()) return reader_.fail("input ended early");
        size_t length = static_cast<std::uint8_t>(reader_.input()[reader_.position()]) | (static_cast<std::uint8_t>(reader_.input()[reader_.position() + 1]) << 8);
        size_t inverse = static_cast<std::uint8_t>(reader_.input()[reader_.position() + 2]) | (static_cast<std::uint8_t>(reader_.input()[reader_.position() + 3]) << 8);
        reader_.skip(4);
        if (length != (~inverse & 0xFFFF)) return reader_.fail("bad stored block length");
        if (reader_.position() + length > reader_.input().size()) return reader_.fail("input ended early");
        if (output_.size() + length > max_output_) return reader_.fail("output too large");
        output_.append(reader_.input(), reader_.position(), length);
        reader_.skip(length);
        return true;
    }

    bool codes(const Huffman& literals, const Huffman& distances) {
        while (true) {
            int symbol = reader_.decode(literals);
            if (symbol < 0) return false;
            if (symbol < 256) {
                if (output_.size() >= max_output_) return reader_.fail("output too large");
                output_.push_back(static_cast<char>(symbol));
            } else if (symbol == 256) {
                return true;
            } else if (!copy_match(symbol - 257, distances)) {
                return false;
            }
        }
    }

    bool copy_match(int length_symbol, const Huffman& distances) {
        if (length_symbol >= 29) return reader_.fail("bad length symbol");
        int length = kLengthBase[length_symbol] + reader_.bits(kLengthExtra[length_symbol]);
        int distance_symbol = reader_.decode(distances);
        if (distance_symbol < 0) return false;
        if (distance_symbol >= kMaxDistanceCodes) return reader_.fail("bad distance symbol");
        size_t distance = static_cast<size_t>(kDistanceBase[distance_symbol] + reader_.bits(kDistanceExtra[distance_symbol]));
        if (reader_.failed()) return false;
        if (distance > output_.size()) return reader_.fail("distance too far back");
        if (output_.size() + static_cast<size_t>(length) > max_output_) return reader_.fail("output too large");
        for (int copied = 0; copied < length; ++copied) {
            output_.push_back(output_[output_.size() - distance]);
        }
        return true;
    }

    bool fixed_block() {
        short lengths[kFixedLiteralCodes];
        int symbol = 0;
        for (; symbol < 144; ++symbol) lengths[symbol] = 8;
        for (; symbol < 256; ++symbol) lengths[symbol] = 9;
        for (; symbol < 280; ++symbol) lengths[symbol] = 7;
        for (; symbol < kFixedLiteralCodes; ++symbol) lengths[symbol] = 8;
        Huffman literals;
        build_huffman(literals, lengths, kFixedLiteralCodes);
        short distance_lengths[kMaxDistanceCodes];
        for (short& length : distance_lengths) length = 5;
        Huffman distances;
        build_huffman(distances, distance_lengths, kMaxDistanceCodes);
        return codes(literals, distances);
    }

    bool dynamic_block() {
        static const short order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
        int literal_count = reader_.bits(5) + 257;
        int distance_count = reader_.bits(5) + 1;
        int code_length_count = reader_.bits(4) + 4;
        if (reader_.failed()) return false;
        if (literal_count > kMaxLiteralCodes || distance_count > kMaxDistanceCodes) return reader_.fail("bad code counts");
        short lengths[kMaxLiteralCodes + kMaxDistanceCodes] = {};
        for (int index = 0; index < code_length_count; ++index) lengths[order[index]] = static_cast<short>(reader_.bits(3));
        Huffman length_codes;
        if (build_huffman(length_codes, lengths, 19) != 0) return reader_.fail("bad code length code");
        if (!read_lengths(length_codes, lengths, literal_count + distance_count)) return false;
        Huffman literals;
        int literal_status = build_huffman(literals, lengths, literal_count);
        if (literal_status < 0 || (literal_status > 0 && literal_count - literals.count[0] != 1)) return reader_.fail("bad literal code");
        Huffman distances;
        int distance_status = build_huffman(distances, lengths + literal_count, distance_count);
        if (distance_status < 0 || (distance_status > 0 && distance_count - distances.count[0] != 1)) return reader_.fail("bad distance code");
        return codes(literals, distances);
    }

    bool read_lengths(const Huffman& length_codes, short* lengths, int total) {
        int index = 0;
        while (index < total) {
            int symbol = reader_.decode(length_codes);
            if (symbol < 0) return false;
            if (symbol < 16) {
                lengths[index++] = static_cast<short>(symbol);
                continue;
            }
            int previous = 0;
            int repeat = 0;
            if (symbol == 16) {
                if (index == 0) return reader_.fail("repeat with no previous length");
                previous = lengths[index - 1];
                repeat = 3 + reader_.bits(2);
            } else if (symbol == 17) {
                repeat = 3 + reader_.bits(3);
            } else {
                repeat = 11 + reader_.bits(7);
            }
            if (reader_.failed()) return false;
            if (index + repeat > total) return reader_.fail("too many code lengths");
            while (repeat-- > 0) lengths[index++] = static_cast<short>(previous);
        }
        if (lengths[256] == 0) return reader_.fail("no end-of-block code");
        return true;
    }

    BitReader reader_;
    size_t max_output_;
    std::string& output_;
};

}  // namespace

bool raw_inflate(const std::string& input, size_t start, size_t max_output_bytes, std::string& output,
                 size_t& end_position, std::string& error) {
    Inflater inflater(input, start, max_output_bytes, output);
    if (!inflater.run(error)) {
        return false;
    }
    end_position = inflater.position();
    return true;
}

}  // namespace witty
