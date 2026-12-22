// MODULE: tests/clipboard/clipboard_posix_test
// RESPONSIBILITY: Test the Linux clipboard: the in-memory fallback used when SDL has no video
//                 subsystem, and the real system-clipboard round trip (incl. \r\n normalization)
//                 when a display is available - skips the system-clipboard cases on a machine with
//                 no display/driver (headless CI), same convention as render/gl_renderer_test.
// DEPENDS ON: clipboard/clipboard.h, SDL
// EXPOSES: main
#include <SDL.h>

#include <string>

#include "check.h"
#include "clipboard/clipboard.h"

namespace {

// No SDL_Init(SDL_INIT_VIDEO) has run yet in this test binary at this point, so
// system_clipboard_available() is false and get/set fall back to the in-memory clipboard.
int test_empty_clipboard_reads_as_empty_text() {
    std::string text = "stale";
    CHECK(witty::get_clipboard_text(nullptr, text));
    CHECK(text.empty());
    return 0;
}

int test_round_trip_without_video_uses_in_memory_fallback() {
    const std::string text = "witty \xC3\xA9 test\nline two";
    CHECK(witty::set_clipboard_text(nullptr, text));
    std::string read_back;
    CHECK(witty::get_clipboard_text(nullptr, read_back));
    CHECK(read_back == text);
    return 0;
}

// True once SDL's video subsystem is up - that's the only signal clipboard_posix.cpp itself uses
// to decide whether to touch the real system clipboard instead of the in-memory fallback.
bool open_video() { return SDL_Init(SDL_INIT_VIDEO) == 0; }

// Regression test for the bug found live 2026-12-22: pasting text copied in another
// application (e.g. a browser, or this chat) into Witty did nothing, because the shipped
// get_clipboard_text never read the real X11/Wayland clipboard at all - only Witty's own
// previous copy, round-tripped purely in memory. Confirmed live with a GTK-set CLIPBOARD
// selection and Ctrl+Shift+V producing no inserted text. Skipped (not failed) when this
// machine can give SDL no video subsystem (headless CI, no $DISPLAY) - same as
// render/gl_renderer_test's own skip-when-no-display convention.
int test_round_trip_with_video_uses_real_system_clipboard() {
    if (!open_video()) {
        SDL_Quit();
        return 0;
    }
    const std::string text = "witty system clipboard probe";
    CHECK(witty::set_clipboard_text(nullptr, text));
    std::string read_back;
    CHECK(witty::get_clipboard_text(nullptr, read_back));
    CHECK(read_back == text);
    // Confirms the write actually reached the real system clipboard, not just our own
    // in-memory fallback - a bug that silently kept using the fallback while
    // system_clipboard_available() happened to read true would pass the two lines above
    // but fail this one.
    char* raw = SDL_GetClipboardText();
    CHECK(raw != nullptr);
    std::string system_value(raw);
    SDL_free(raw);
    CHECK(system_value == text);
    SDL_Quit();
    return 0;
}

// Text pasted from outside Witty may carry CRLF or bare CR line ends (common from Windows-
// authored clipboard content); the terminal only ever wants "\n".
int test_crlf_from_system_clipboard_is_normalized() {
    if (!open_video()) {
        SDL_Quit();
        return 0;
    }
    CHECK(SDL_SetClipboardText("a\r\nb\rc") == 0);
    std::string read_back;
    CHECK(witty::get_clipboard_text(nullptr, read_back));
    CHECK(read_back == "a\nb\nc");
    SDL_Quit();
    return 0;
}

}  // namespace

int main() {
    int failures = test_empty_clipboard_reads_as_empty_text() + test_round_trip_without_video_uses_in_memory_fallback() +
                   test_round_trip_with_video_uses_real_system_clipboard() + test_crlf_from_system_clipboard_is_normalized();
    return failures == 0 ? 0 : 1;
}
