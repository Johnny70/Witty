// MODULE: tests/update/zip_reader_test
// RESPONSIBILITY: Test taking witty.exe out of zip archives, including damaged and hostile ones.
// DEPENDS ON: update/zip_reader.h, tests/update/stored_zip.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "update/stored_zip.h"
#include "update/zip_reader.h"

namespace {

// Made with Python's zipfile (deflate): other.txt = "hello", witty.exe = "MZ" + 20 x "witty program bytes. ".
const char* const kDeflatedZipHex =
    "504b03041400000008003c417c5d86a610360700000005000000090000006f74"
    "6865722e747874cb48cdc9c90700504b03041400000008003c417c5de1344c21"
    "1d000000a60100000900000077697474792e657865f38d2acf2c29a9542828ca"
    "4f2f4acc5548aa2c492dd65318151c548200504b010214001400000008003c41"
    "7c5d86a610360700000005000000090000000000000000000000800100000000"
    "6f746865722e747874504b010214001400000008003c417c5de1344c211d0000"
    "00a601000009000000000000000000000080012e00000077697474792e657865"
    "504b050600000000020002006e000000720000000000";
// The same witty.exe stored, and two entries both called witty.exe.
const char* const kStoredZipHex =
    "504b03041400000000003c417c5de1344c21a6010000a6010000090000007769"
    "7474792e6578654d5a77697474792070726f6772616d2062797465732e207769"
    "7474792070726f6772616d2062797465732e2077697474792070726f6772616d"
    "2062797465732e2077697474792070726f6772616d2062797465732e20776974"
    "74792070726f6772616d2062797465732e2077697474792070726f6772616d20"
    "62797465732e2077697474792070726f6772616d2062797465732e2077697474"
    "792070726f6772616d2062797465732e2077697474792070726f6772616d2062"
    "797465732e2077697474792070726f6772616d2062797465732e207769747479"
    "2070726f6772616d2062797465732e2077697474792070726f6772616d206279"
    "7465732e2077697474792070726f6772616d2062797465732e20776974747920"
    "70726f6772616d2062797465732e2077697474792070726f6772616d20627974"
    "65732e2077697474792070726f6772616d2062797465732e2077697474792070"
    "726f6772616d2062797465732e2077697474792070726f6772616d2062797465"
    "732e2077697474792070726f6772616d2062797465732e207769747479207072"
    "6f6772616d2062797465732e20504b010214001400000000003c417c5de1344c"
    "21a6010000a60100000900000000000000000000008001000000007769747479"
    "2e657865504b0506000000000100010037000000cd0100000000";
const char* const kDuplicateZipHex =
    "504b03041400000000003c417c5de1344c21a6010000a6010000090000007769"
    "7474792e6578654d5a77697474792070726f6772616d2062797465732e207769"
    "7474792070726f6772616d2062797465732e2077697474792070726f6772616d"
    "2062797465732e2077697474792070726f6772616d2062797465732e20776974"
    "74792070726f6772616d2062797465732e2077697474792070726f6772616d20"
    "62797465732e2077697474792070726f6772616d2062797465732e2077697474"
    "792070726f6772616d2062797465732e2077697474792070726f6772616d2062"
    "797465732e2077697474792070726f6772616d2062797465732e207769747479"
    "2070726f6772616d2062797465732e2077697474792070726f6772616d206279"
    "7465732e2077697474792070726f6772616d2062797465732e20776974747920"
    "70726f6772616d2062797465732e2077697474792070726f6772616d20627974"
    "65732e2077697474792070726f6772616d2062797465732e2077697474792070"
    "726f6772616d2062797465732e2077697474792070726f6772616d2062797465"
    "732e2077697474792070726f6772616d2062797465732e207769747479207072"
    "6f6772616d2062797465732e20504b03041400000000003c417c5ddf23800f03"
    "000000030000000900000077697474792e6578654d5a32504b01021400140000"
    "0000003c417c5de1344c21a6010000a601000009000000000000000000000080"
    "010000000077697474792e657865504b010214001400000000003c417c5ddf23"
    "800f03000000030000000900000000000000000000008001cd01000077697474"
    "792e657865504b050600000000020002006e000000f70100000000";

std::string from_hex(const std::string& hex) {
    std::string bytes;
    for (size_t index = 0; index + 1 < hex.size(); index += 2) {
        bytes.push_back(static_cast<char>(std::stoi(hex.substr(index, 2), nullptr, 16)));
    }
    return bytes;
}

std::string expected_program() {
    std::string program = "MZ";
    for (int repeat = 0; repeat < 20; ++repeat) {
        program += "witty program bytes. ";
    }
    return program;
}

int test_deflated_entry_is_unpacked() {
    std::string output;
    std::string error;
    CHECK(witty::extract_zip_entry(from_hex(kDeflatedZipHex), "witty.exe", 1000, output, error));
    CHECK(output == expected_program());
    return 0;
}

int test_stored_entry_is_unpacked() {
    std::string output;
    std::string error;
    CHECK(witty::extract_zip_entry(from_hex(kStoredZipHex), "witty.exe", 1000, output, error));
    CHECK(output == expected_program());
    CHECK(witty::extract_zip_entry(witty_test::make_stored_zip("witty.exe", "MZabc"), "witty.exe", 100, output, error));
    CHECK(output == "MZabc");
    return 0;
}

int test_missing_or_repeated_entry_is_refused() {
    std::string output;
    std::string error;
    CHECK(!witty::extract_zip_entry(from_hex(kStoredZipHex), "other.txt", 1000, output, error));
    CHECK(!error.empty());
    CHECK(!witty::extract_zip_entry(witty_test::make_stored_zip("sub/witty.exe", "MZ"), "witty.exe", 100, output, error));
    CHECK(!witty::extract_zip_entry(from_hex(kDuplicateZipHex), "witty.exe", 1000, output, error));
    CHECK(error.find("more than once") != std::string::npos);
    return 0;
}

int test_damaged_archives_are_refused() {
    std::string output;
    std::string error;
    std::string good = witty_test::make_stored_zip("witty.exe", "MZabc");
    CHECK(!witty::extract_zip_entry("", "witty.exe", 100, output, error));
    CHECK(!witty::extract_zip_entry("not a zip file at all, just text", "witty.exe", 100, output, error));
    CHECK(!witty::extract_zip_entry(good.substr(0, good.size() - 10), "witty.exe", 100, output, error));
    CHECK(!witty::extract_zip_entry(witty_test::make_stored_zip("witty.exe", "MZabc", 0, 12345), "witty.exe", 100, output, error));
    CHECK(error.find("damaged") != std::string::npos);
    CHECK(output.empty());
    return 0;
}

int test_encrypted_and_oversized_entries_are_refused() {
    std::string output;
    std::string error;
    CHECK(!witty::extract_zip_entry(witty_test::make_stored_zip("witty.exe", "MZabc", 1), "witty.exe", 100, output, error));
    CHECK(!witty::extract_zip_entry(witty_test::make_stored_zip("witty.exe", "MZabc"), "witty.exe", 4, output, error));
    CHECK(error.find("larger") != std::string::npos);
    return 0;
}

int test_damaged_deflate_data_is_refused() {
    std::string output;
    std::string error;
    std::string zip = from_hex(kDeflatedZipHex);
    std::string broken = zip;
    size_t data_start = zip.find("witty.exe") + 9;  // first local header holding this name, no extra field
    broken[data_start] = static_cast<char>(0xFF);
    CHECK(!witty::extract_zip_entry(broken, "witty.exe", 1000, output, error));
    return 0;
}

}  // namespace

int main() {
    int failures = test_deflated_entry_is_unpacked() + test_stored_entry_is_unpacked() +
                   test_missing_or_repeated_entry_is_refused() + test_damaged_archives_are_refused() +
                   test_encrypted_and_oversized_entries_are_refused() + test_damaged_deflate_data_is_refused();
    return failures == 0 ? 0 : 1;
}
