// MODULE: vt/osc_text_sizing
// RESPONSIBILITY: Execute OSC 66 (Kitty text sizing) in a reduced form: print the text, reserve the cells.
// DEPENDS ON: vt/screen.h, vt/utf8_decoder.h, vt/char_width.h
// EXPOSES: handle_text_sizing
#pragma once

#include <string>

#include "vt/screen.h"

namespace witty {

constexpr size_t kMaxTextSizingBytes = 4096;

// `argument` is "metadata;text" (the part of the OSC string after "66;"). Metadata is ':' separated
// key=value pairs; s (scale 1-7) and w (width in cells 0-7) are used, other keys are ignored.
// The text is printed once at normal size. With w>0 the text is padded with spaces to w cells, and
// with s>1 (and w=0) to s times its natural width (at most 512 cells), so the layout matches a
// renderer that scales.
// Invalid metadata or text without a ';' is ignored. The text is limited to kMaxTextSizingBytes.
void handle_text_sizing(Screen& screen, const std::string& argument);

}  // namespace witty
