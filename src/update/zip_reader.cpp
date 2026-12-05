// MODULE: update/zip_reader
// RESPONSIBILITY: Implementation of extract_zip_entry (central directory lookup, local header, inflate, CRC-32).
// DEPENDS ON: update/zip_reader.h, vt/graphics/inflate_raw.h, log/log.h
// EXPOSES: see zip_reader.h
#include "update/zip_reader.h"

#include <cstdint>

#include "log/log.h"
#include "vt/graphics/inflate_raw.h"

namespace witty {

namespace {

constexpr uint32_t kEndRecordSignature = 0x06054B50;
constexpr uint32_t kCentralEntrySignature = 0x02014B50;
constexpr uint32_t kLocalHeaderSignature = 0x04034B50;
constexpr size_t kEndRecordSize = 22;
constexpr size_t kCentralEntrySize = 46;
constexpr size_t kLocalHeaderSize = 30;
constexpr size_t kMaxCommentSize = 65535;
constexpr uint16_t kEncryptedFlag = 0x0001;
constexpr uint16_t kMethodStored = 0;
constexpr uint16_t kMethodDeflate = 8;
constexpr uint32_t kUnsetZip64 = 0xFFFFFFFF;

struct ZipEntry {
    uint16_t flags = 0;
    uint16_t method = 0;
    uint32_t crc32 = 0;
    uint32_t compressed_size = 0;
    uint32_t uncompressed_size = 0;
    uint32_t local_header_offset = 0;
};

uint16_t read16(const std::string& bytes, size_t offset) {
    return static_cast<uint16_t>(static_cast<unsigned char>(bytes[offset]) |
                                 (static_cast<unsigned char>(bytes[offset + 1]) << 8));
}

uint32_t read32(const std::string& bytes, size_t offset) {
    return static_cast<uint32_t>(read16(bytes, offset)) | (static_cast<uint32_t>(read16(bytes, offset + 2)) << 16);
}

uint32_t crc32_of(const std::string& bytes) {
    uint32_t crc = 0xFFFFFFFF;
    for (char character : bytes) {
        crc ^= static_cast<unsigned char>(character);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (0xEDB88320 & (0 - (crc & 1)));
        }
    }
    return ~crc;
}

// Offset of the end-of-central-directory record, or -1.
long find_end_record(const std::string& zip) {
    if (zip.size() < kEndRecordSize) {
        return -1;
    }
    size_t lowest = zip.size() > kEndRecordSize + kMaxCommentSize ? zip.size() - kEndRecordSize - kMaxCommentSize : 0;
    for (size_t offset = zip.size() - kEndRecordSize + 1; offset-- > lowest;) {
        if (read32(zip, offset) == kEndRecordSignature) {
            return static_cast<long>(offset);
        }
    }
    return -1;
}

// Finds the one central directory entry called `name`. False with `error` when missing, repeated or malformed.
bool find_entry(const std::string& zip, const std::string& name, ZipEntry& entry, std::string& error) {
    long end_offset = find_end_record(zip);
    if (end_offset < 0) {
        error = "zip: this is not a zip file";
        return false;
    }
    size_t end = static_cast<size_t>(end_offset);
    size_t entry_count = read16(zip, end + 10);
    size_t directory_size = read32(zip, end + 12);
    size_t offset = read32(zip, end + 16);
    if (offset > zip.size() || directory_size > zip.size() - offset) {
        error = "zip: the file list lies outside the file";
        return false;
    }
    size_t directory_end = offset + directory_size;
    int matches = 0;
    for (size_t index = 0; index < entry_count; ++index) {
        if (offset + kCentralEntrySize > directory_end || read32(zip, offset) != kCentralEntrySignature) {
            error = "zip: the file list is damaged";
            return false;
        }
        size_t name_length = read16(zip, offset + 28);
        size_t extra_length = read16(zip, offset + 30);
        size_t comment_length = read16(zip, offset + 32);
        size_t next = offset + kCentralEntrySize + name_length + extra_length + comment_length;
        if (next > directory_end) {
            error = "zip: the file list is damaged";
            return false;
        }
        if (zip.compare(offset + kCentralEntrySize, name_length, name) == 0 && name_length == name.size()) {
            entry.flags = read16(zip, offset + 8);
            entry.method = read16(zip, offset + 10);
            entry.crc32 = read32(zip, offset + 16);
            entry.compressed_size = read32(zip, offset + 20);
            entry.uncompressed_size = read32(zip, offset + 24);
            entry.local_header_offset = read32(zip, offset + 42);
            ++matches;
        }
        offset = next;
    }
    if (matches != 1) {
        error = matches == 0 ? "zip: " + name + " is not in the archive" : "zip: " + name + " appears more than once";
        return false;
    }
    return true;
}

bool check_entry(const ZipEntry& entry, size_t max_size, std::string& error) {
    if ((entry.flags & kEncryptedFlag) != 0 || (entry.method != kMethodStored && entry.method != kMethodDeflate)) {
        error = "zip: the entry is encrypted or uses an unsupported compression";
    } else if (entry.compressed_size == kUnsetZip64 || entry.uncompressed_size == kUnsetZip64 ||
               entry.local_header_offset == kUnsetZip64) {
        error = "zip: zip64 archives are not supported";
    } else if (entry.uncompressed_size > max_size) {
        error = "zip: the entry is larger than allowed";
    }
    return error.empty();
}

}  // namespace

bool extract_zip_entry(const std::string& zip, const std::string& entry_name, size_t max_size, std::string& output,
                       std::string& error) {
    output.clear();
    error.clear();
    ZipEntry entry;
    if (!find_entry(zip, entry_name, entry, error) || !check_entry(entry, max_size, error)) {
        log_error("zip_reader", error);
        return false;
    }
    size_t header = entry.local_header_offset;
    if (header > zip.size() || zip.size() - header < kLocalHeaderSize || read32(zip, header) != kLocalHeaderSignature) {
        error = "zip: the local header of the entry is damaged";
        log_error("zip_reader", error);
        return false;
    }
    size_t data_start = header + kLocalHeaderSize + read16(zip, header + 26) + read16(zip, header + 28);
    if (data_start > zip.size() || entry.compressed_size > zip.size() - data_start) {
        error = "zip: the data of the entry lies outside the file";
        log_error("zip_reader", error);
        return false;
    }
    std::string packed = zip.substr(data_start, entry.compressed_size);
    bool unpacked = true;
    if (entry.method == kMethodStored) {
        output = packed;
    } else {
        size_t end_position = 0;
        unpacked = raw_inflate(packed, 0, entry.uncompressed_size, output, end_position, error);
    }
    if (!unpacked || output.size() != entry.uncompressed_size || crc32_of(output) != entry.crc32) {
        if (error.empty()) {
            error = "zip: the entry is damaged (size or checksum differs)";
        }
        log_error("zip_reader", error);
        output.clear();
        return false;
    }
    return true;
}

}  // namespace witty
