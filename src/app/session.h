// MODULE: app/session
// RESPONSIBILITY: Own one terminal session: Pty, reader thread, VT parser and Screen.
// DEPENDS ON: pty/pty.h, pty/pty_reader.h, pty/byte_queue.h, vt/parser.h, vt/screen.h
// EXPOSES: Session
#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>

#include "pty/byte_queue.h"
#include "pty/pty.h"
#include "pty/pty_reader.h"
#include "vt/parser.h"
#include "vt/screen.h"

namespace witty {

// Threading: everything except the two callbacks runs on the UI thread. `on_output` and
// `on_exit` run on the reader thread and must only post a message to the UI thread.
class Session {
public:
    Session(int columns, int rows, int scrollback_lines, std::function<void()> on_output,
            std::function<void()> on_exit);
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    // Returns false and fills `error` on failure.
    // `working_directory` is the folder the shell starts in; empty = the folder of Witty itself.
    bool start(const std::wstring& command_line, const std::wstring& working_directory, std::string& error);
    void stop();

    void send_input(const std::string& bytes);
    // Feeds queued pty output into the parser. Returns true if anything was processed.
    bool process_pending_output();
    // Feeds bytes straight into the parser (used by tests and by process_pending_output).
    void feed_output(const std::string& bytes);
    void resize(int columns, int rows);
    // Tells the screen how large a cell is, so images can be sized in cells.
    void set_cell_pixel_size(int width, int height);

    const Screen& screen() const;
    void set_theme(const Theme& theme);
    // The cursor of the config (see Screen::set_default_cursor).
    void set_default_cursor(CursorShape shape, bool blink);
    // Host events recorded by the parser; each call hands the event over and clears it.
    std::optional<std::string> take_clipboard_write();
    int take_bell_count();
    // True once the shell process ended (set on the reader thread before `on_exit` runs).
    bool exited() const;

private:
    Screen screen_;
    Parser parser_;
    std::unique_ptr<Pty> pty_;
    ByteQueue queue_;
    std::function<void()> on_output_;
    std::function<void()> on_exit_;
    void watch_process();

    std::atomic<bool> exited_{false};
    std::atomic<bool> stopping_{false};
    std::thread process_watcher_;
    std::unique_ptr<PtyReader> reader_;
};

}  // namespace witty
