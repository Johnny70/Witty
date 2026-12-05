// MODULE: app/paste_confirmation
// RESPONSIBILITY: Decide when a paste must be confirmed first, and count its lines.
// DEPENDS ON: standard library
// EXPOSES: paste_needs_confirmation, paste_line_count
#pragma once

#include <string>

namespace witty {

// Number of lines of `text`: the line breaks that have text after them, plus one. A single
// trailing line break does not add a line ("ls\n" is one line).
int paste_line_count(const std::string& text);

// True when `enabled`, the program has not asked for bracketed paste (it would not run the
// lines by itself then) and the text has more than one line.
bool paste_needs_confirmation(const std::string& text, bool bracketed, bool enabled);

}  // namespace witty
