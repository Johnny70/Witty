// MODULE: app/pane
// RESPONSIBILITY: One terminal pane: a shell session plus its scroll/selection state.
// DEPENDS ON: app/session.h, app/interaction.h
// EXPOSES: Pane
#pragma once

#include <functional>

#include "app/interaction.h"
#include "app/session.h"

namespace witty {

struct Pane {
    // `wake` runs on the reader thread when output arrives or the shell exits.
    Pane(int pane_id, int columns, int rows, int scrollback_lines, const Theme& theme,
         std::function<void()> wake)
        : id(pane_id), session(columns, rows, scrollback_lines, wake, wake) {
        session.set_theme(theme);
    }

    int id;
    Session session;
    Interaction interaction;
};

}  // namespace witty
