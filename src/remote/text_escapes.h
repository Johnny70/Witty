// MODULE: remote/text_escapes
// RESPONSIBILITY: Decode the backslash escapes of text arguments in the remote control protocol.
// DEPENDS ON: standard library
// EXPOSES: decode_text_escapes
#pragma once

#include <string>

namespace witty {

// Escapes: \n \r \t \e \ \xHH. Returns false and fills `error` for a lone backslash or an unknown escape.
bool decode_text_escapes(const std::string& encoded, std::string& decoded, std::string& error);

}  // namespace witty
