// MODULE: vt/graphics/base64
// RESPONSIBILITY: Strict base64 decoding for graphics protocol payloads.
// DEPENDS ON: standard library
// EXPOSES: decode_base64
#pragma once

#include <string>

namespace witty {

// Standard alphabet, padding optional. Returns false and leaves `output` empty when `text`
// contains any other character or has an impossible length.
bool decode_base64(const std::string& text, std::string& output);

}  // namespace witty
