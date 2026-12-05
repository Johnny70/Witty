// MODULE: tests/vt/graphics/inflate_dynamic_test
// RESPONSIBILITY: Test inflating a zlib stream whose deflate block uses dynamic Huffman codes.
// DEPENDS ON: vt/graphics/inflate.h, vt/graphics/base64.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/graphics/base64.h"
#include "vt/graphics/inflate.h"

namespace {

// Python: random.seed(7); data = bytes(random.choice(b"aaaaaaabbbbccdeefgh newline") for _ in range(3000));
// zlib.compress(data, 9). The first deflate block has BTYPE 2 (dynamic Huffman).
const std::string kCompressedBase64 =
    "eNpFlmG2YyEIg/+7CrcGCNf9r2C+xL4zM+e1va0CJiGYUSvii7oxEXFOZHwnbuRaN+4tPUceXm5+wTcrSg+xo7+TfbsyWXRzOjt3"
    "xChGH6LezNqsiEj9rdtZFV3ay3PwxHvXl3G+PFVJCUG4vnrly9o3Y/YiV5X2rtIS7SYTVVC5PuyKRS6H4186TOtIo2onVySfKr+P"
    "z+xNcg2VUFmyu0sHZQe591YaUCFdnJVR7aSk6xV78/SBRCzCn/A5JjkqsLH0zhllHDZv17oF4MzXeuc/edkOVLOHlPwwBPiUjP0p"
    "sLVqqaJWdt7PFF9TM19+3XyaneN1AooFSVVz2wlEAAeOrSe2w5N48ULxkM4LBn4eqoW6WAeQWZTaXD7yUi3Bl1ukmEaA+0y4sAOh"
    "HEHryGiIiISPO2CqxTAXs0BkBjUt88vBCgRWrE/gtwvQSRV2dSto7MXO7Wj7inBxSrKEXePYKoa6yzLgcKhqUT1pTRevoCJJKXBZ"
    "ECRWjccgSRJ5tONQkhk9cLVS8dFvppLXQkdfiW0TR8V9XACwKmSS/BQnVBt00jADIvqlFkEcVR1Q04+cieUMwU4AgYxlFQEQIeBJ"
    "OciMKtQXxqxZQrGG9IgaId5WLFXGpm6VtUUKrybtNQGFj0jTVj+Xqi+piQD16TdRn2LldSWycSHp0DqLwTz9fkYK2TTdiGygozVV"
    "568jT1uuvY0ObfFgMbdX6ZNWAPqlcsCyrN8Qx4UItgredHPUK9/5T0nKrP/cI2hH8qEkMCFs4Vr1JHtUSN3yYT9J7W7iKtoYlLCM"
    "CCsTQlslK3rJjWuYW1zrWwkqV3D3KNyGv94dVldRUtPjkkXaZZaRd3Dt53WLLbZeOv0pUCblpkMDtACM57fgwqo0TFteglG6Veme"
    "Q+PbK5b9R8fALc+V6ijSELWqkJ8BS21Mdo+5F89u8NifkMFGZ62zZQQp2jhFiwixY8ny9XfGD/NnLMU5auE5fCM8SHsFmOPGM8b1"
    "q+5/RnX3suTUZRDl9iDWaETA0oiLjzhX2hnbhwTWF7e5z4utLfm6qDnL5nI+drpHN5gUU4c1EqhKy7a1SYi8jLXlcsSsirArShx4"
    "wLg+FIC+mGpHA0/Op85f8lPWSs2bWtfbpQGogXIpq8XhqCukna3VadM8Z9W150w+HRITq6Ps0/AdGpjqP3up7KXP9uHKaCCl+7yX"
    "cwgJCQ7NM5bQpOwy7IBHp6YOWaPgkDtfdRTdQGk//8SzVMPxwTVstPE866KQ0VT8SQB/VqL67ms+Ta751CFLwl5tltXxGkKZHjPn"
    "Ui1Djx/cdVJHny/c4MtO9AY2/PQjQmL6iWQ/y5N91XWh4AhMJTrtPltk7rzwUXSVnSR9P9Hfx92BYWwX2e7u69nyCc2rsdrz0yrP"
    "t2oenrXeDUJj9A32qxsHnNz9ZrSF/ZX4X1bPRRQjhyz3hbROr67XguTV3YBpJLG+CRbvp+090oB801Ndv2nc5znemu/mofMjqvie"
    "hWgARb3LALtHSo83rmR68Qa60DGaSOh6mtNNlKjC0KZYlXw4FgPIRggQdvTR3LXLeDZ+8fPbS6r2+bXqKolufKrySoqrzt4y/5K3"
    "Y0Wl640qlTDkG6+fT1kwYhDKnxbDozefWY7ueZ8FrTDEZ/Jx3wMigP9y92ObOnF0d79Ho1v606WNk1LRvNsPDSKIaGOp7qDi5qTc"
    "fCQMM1NSs1pIs1Ez675G3daymKA/86Ph5yiwr5OKXvSkvErC3LIcnd2+T5MO5xY5vgwuAX1fCWqyelbZwLdwLuoR2hocvk70Vjup"
    "iHo3Et2gevtqdXWB1PGfCeTxPKHiI1v5B04YKNU=";

constexpr size_t kExpectedBytes = 3000;
constexpr unsigned long kExpectedByteSum = 272536;

}  // namespace

int main() {
    std::string compressed;
    CHECK(witty::decode_base64(kCompressedBase64, compressed));
    CHECK(((static_cast<unsigned char>(compressed[2]) >> 1) & 3) == 2);  // dynamic block

    std::string output;
    std::string error;
    CHECK(witty::zlib_inflate(compressed, 10000, output, error));
    CHECK(output.size() == kExpectedBytes);
    unsigned long sum = 0;
    for (char character : output) {
        sum += static_cast<unsigned char>(character);
    }
    CHECK(sum == kExpectedByteSum);

    CHECK(!witty::zlib_inflate(compressed, kExpectedBytes - 1, output, error));  // output limit
    std::string truncated = compressed.substr(0, compressed.size() / 2);
    CHECK(!witty::zlib_inflate(truncated, 10000, output, error) && output.empty());
    return 0;
}
