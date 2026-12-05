// MODULE: vt/cell_text
// RESPONSIBILITY: Implementation of append_cell_text.
// DEPENDS ON: vt/cell_text.h, vt/utf8_encoder.h
// EXPOSES: see cell_text.h
#include "vt/cell_text.h"

#include "vt/utf8_encoder.h"

namespace witty {

void append_cell_text(std::string& output, const Cell& cell) {
    if (cell.continuation) {
        return;
    }
    append_utf8(output, cell.codepoint);
    for (char32_t mark : cell.combining) {
        if (mark != 0) {
            append_utf8(output, mark);
        }
    }
}

}  // namespace witty
