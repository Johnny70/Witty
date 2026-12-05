// MODULE: tests/config/live_settings_test
// RESPONSIBILITY: Test which settings a reload takes over.
// DEPENDS ON: config/live_settings.h
// EXPOSES: main
#include "check.h"
#include "config/live_settings.h"

namespace {

int test_live_settings_are_taken_and_the_rest_is_kept() {
    witty::Config running;
    running.font_size = 20.0f;
    running.scrollback_lines = 500;
    running.window_width = 1234;
    running.restore_session = true;
    witty::Config reloaded;
    reloaded.font_size = 30.0f;
    reloaded.scrollback_lines = 900;
    reloaded.window_width = 400;
    reloaded.restore_session = false;
    reloaded.theme.background = witty::Rgb{1, 2, 3};
    reloaded.cursor_shape = witty::CursorShape::Bar;
    reloaded.cursor_blink = true;
    reloaded.padding = 7;
    reloaded.key_bindings.push_back(witty::KeyBinding{'Y', true, true, witty::Command::NewTab});
    witty::Config result = witty::with_live_settings(running, reloaded);
    CHECK(result.theme.background == (witty::Rgb{1, 2, 3}));
    CHECK(result.cursor_shape == witty::CursorShape::Bar && result.cursor_blink && result.padding == 7);
    CHECK(result.key_bindings.size() == 1);
    CHECK(result.font_size == 20.0f && result.scrollback_lines == 500 && result.window_width == 1234);
    CHECK(result.restore_session);
    return 0;
}

}  // namespace

int main() {
    int failures = test_live_settings_are_taken_and_the_rest_is_kept();
    return failures == 0 ? 0 : 1;
}
