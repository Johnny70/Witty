// MODULE: vt/screen_prompts
// RESPONSIBILITY: Remembering where shell prompts start (OSC 133;A) so the view can jump between them.
// DEPENDS ON: vt/screen.h
// EXPOSES: see screen.h (mark_prompt, prompt_lines)
#include "vt/screen.h"

namespace witty {

namespace {
constexpr size_t kMaxPromptMarks = 1000;
}  // namespace

void Screen::mark_prompt() {
    if (alternate_active_) {
        return;
    }
    std::int64_t id = scrollback_.trimmed_total() + scrollback_lines() + cursor_row_;
    if (!prompt_marks_.empty() && prompt_marks_.back() == id) {
        return;
    }
    prompt_marks_.push_back(id);
    if (prompt_marks_.size() > kMaxPromptMarks) {
        prompt_marks_.pop_front();
    }
}

std::vector<int> Screen::prompt_lines() const {
    std::vector<int> lines;
    if (alternate_active_) {
        return lines;
    }
    for (std::int64_t id : prompt_marks_) {
        std::int64_t line = id - scrollback_.trimmed_total();
        if (line >= 0) {
            lines.push_back(static_cast<int>(line));
        }
    }
    return lines;
}

}  // namespace witty
