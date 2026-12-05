// MODULE: remote/json_text
// RESPONSIBILITY: Build JSON text pieces for the remote control protocol replies.
// DEPENDS ON: standard library
// EXPOSES: json_quote, json_error_reply
#pragma once

#include <string>

namespace witty {

// Returns `text` as a JSON string literal including the quotes. Control characters become \u00XX.
std::string json_quote(const std::string& text);

// {"ok":false,"error":"<message>"}
std::string json_error_reply(const std::string& message);

}  // namespace witty
