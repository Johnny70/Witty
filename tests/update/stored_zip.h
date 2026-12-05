// MODULE: tests/update/stored_zip
// RESPONSIBILITY: Build a small zip archive with one stored (uncompressed) entry for tests.
// DEPENDS ON: standard library
// EXPOSES: make_stored_zip
#pragma once

#include <cstdint>
#include <string>

namespace witty_test {

inline void put16(std::string& out, uint16_t value) {
    out.push_back(static_cast<char>(value & 0xFF));
    out.push_back(static_cast<char>(value >> 8));
}

inline void put32(std::string& out, uint32_t value) {
    put16(out, static_cast<uint16_t>(value & 0xFFFF));
    put16(out, static_cast<uint16_t>(value >> 16));
}

inline uint32_t crc32_for_test(const std::string& bytes) {
    uint32_t crc = 0xFFFFFFFF;
    for (char character : bytes) {
        crc ^= static_cast<unsigned char>(character);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (0xEDB88320 & (0 - (crc & 1)));
        }
    }
    return ~crc;
}

// A zip with one stored entry. `flags` and `crc` can be overridden to build damaged archives.
inline std::string make_stored_zip(const std::string& name, const std::string& data, uint16_t flags = 0,
                                   int64_t crc_override = -1) {
    uint32_t crc = crc_override >= 0 ? static_cast<uint32_t>(crc_override) : crc32_for_test(data);
    std::string zip;
    put32(zip, 0x04034B50);
    put16(zip, 20);
    put16(zip, flags);
    put16(zip, 0);
    put32(zip, 0);
    put32(zip, crc);
    put32(zip, static_cast<uint32_t>(data.size()));
    put32(zip, static_cast<uint32_t>(data.size()));
    put16(zip, static_cast<uint16_t>(name.size()));
    put16(zip, 0);
    zip += name + data;
    size_t directory_start = zip.size();
    put32(zip, 0x02014B50);
    put16(zip, 20);
    put16(zip, 20);
    put16(zip, flags);
    put16(zip, 0);
    put32(zip, 0);
    put32(zip, crc);
    put32(zip, static_cast<uint32_t>(data.size()));
    put32(zip, static_cast<uint32_t>(data.size()));
    put16(zip, static_cast<uint16_t>(name.size()));
    put16(zip, 0);
    put16(zip, 0);
    put16(zip, 0);
    put16(zip, 0);
    put32(zip, 0);
    put32(zip, 0);
    zip += name;
    size_t directory_size = zip.size() - directory_start;
    put32(zip, 0x06054B50);
    put16(zip, 0);
    put16(zip, 0);
    put16(zip, 1);
    put16(zip, 1);
    put32(zip, static_cast<uint32_t>(directory_size));
    put32(zip, static_cast<uint32_t>(directory_start));
    put16(zip, 0);
    return zip;
}

}  // namespace witty_test
