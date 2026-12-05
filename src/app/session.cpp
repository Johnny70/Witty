// MODULE: app/session
// RESPONSIBILITY: Implementation of Session.
// DEPENDS ON: app/session.h
// EXPOSES: see session.h
#include "app/session.h"

#include <utility>

#include "app/graphics_file_reader.h"
#include "log/log.h"
#include "text/text_encoding.h"

namespace witty {

Session::Session(int columns, int rows, int scrollback_lines, std::function<void()> on_output,
                 std::function<void()> on_exit)
    : screen_(columns, rows, scrollback_lines),
      parser_(screen_, [this](const std::string& reply) { pty_->write(reply); }),
      pty_(create_pty()),
      on_output_(std::move(on_output)),
      on_exit_(std::move(on_exit)) {
    screen_.set_graphics_file_reader(read_graphics_file);
}

Session::~Session() { stop(); }

bool Session::start(const std::wstring& command_line, const std::wstring& working_directory, std::string& error) {
    PtyConfig config;
    config.columns = screen_.columns();
    config.rows = screen_.rows();
    config.command_line = utf8_from_utf16(command_line);
    config.working_directory = utf8_from_utf16(working_directory);
    if (!pty_->start(config)) {
        error = pty_->last_error();
        return false;
    }
    auto on_reader_exit = [this] {
        exited_ = true;
        on_exit_();
    };
    reader_ = std::make_unique<PtyReader>(*pty_, queue_, on_output_, on_reader_exit);
    reader_->start();
    stopping_ = false;
    process_watcher_ = std::thread([this] { watch_process(); });
    return true;
}

// The pseudo console keeps its output pipe open after the shell ended, so the reader thread
// never sees end-of-file; the shell's exit is detected on the process handle instead.
void Session::watch_process() {
    constexpr unsigned kPollMilliseconds = 100;
    while (!stopping_) {
        if (pty_->wait_for_process_exit(kPollMilliseconds)) {
            exited_ = true;
            on_exit_();
            return;
        }
    }
}

void Session::stop() {
    stopping_ = true;
    if (process_watcher_.joinable()) {
        process_watcher_.join();
    }
    if (reader_ != nullptr) {
        pty_->disconnect();
        reader_->join();
        reader_.reset();
    }
    pty_->close();
}

void Session::send_input(const std::string& bytes) { pty_->write(bytes); }

bool Session::process_pending_output() {
    std::string bytes = queue_.take_all();
    if (bytes.empty()) {
        return false;
    }
    feed_output(bytes);
    return true;
}

void Session::feed_output(const std::string& bytes) {
    parser_.feed(bytes);
    for (const std::string& message : screen_.graphics().take_errors()) {
        log_error("graphics", message);
    }
}

void Session::set_cell_pixel_size(int width, int height) { screen_.set_cell_pixel_size(width, height); }

void Session::resize(int columns, int rows) {
    screen_.resize(columns, rows);
    pty_->resize(columns, rows);
}

const Screen& Session::screen() const { return screen_; }

void Session::set_theme(const Theme& theme) { screen_.set_theme(theme); }

void Session::set_default_cursor(CursorShape shape, bool blink) { screen_.set_default_cursor(shape, blink); }

std::optional<std::string> Session::take_clipboard_write() {
    std::optional<std::string> text = screen_.host_events().clipboard_write;
    screen_.host_events().clipboard_write.reset();
    return text;
}

int Session::take_bell_count() {
    int count = screen_.host_events().bell_count;
    screen_.host_events().bell_count = 0;
    return count;
}

bool Session::exited() const { return exited_; }

}  // namespace witty
