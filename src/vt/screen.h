// MODULE: vt/screen
// RESPONSIBILITY: Character grid with cursor, scroll region and editing operations.
// DEPENDS ON: vt/cell.h
// EXPOSES: Screen
#pragma once

#include <deque>
#include <vector>

#include "theme/theme.h"
#include "vt/cell.h"
#include "vt/graphics/file_reader.h"
#include "vt/graphics/graphics_state.h"
#include "vt/host_events.h"
#include "vt/hyperlinks.h"
#include "vt/keyboard_flags.h"
#include "vt/scrollback.h"
#include "vt/tab_stops.h"
#include "vt/terminal_modes.h"

namespace witty {

// All row/column arguments are 0-based. Counts below 1 are treated as 1 by callers.
// Lines scrolled off the top of a screen-wide scroll region move into the scrollback.
// While the alternate screen is active nothing is pushed to the scrollback and scrollback_lines() is 0.
class Screen {
public:
    // Throws std::invalid_argument when columns or rows is not positive.
    // `max_scrollback_lines` must be positive.
    Screen(int columns, int rows, int max_scrollback_lines = kDefaultMaxScrollbackLines);

    int columns() const;
    int rows() const;
    // Throws std::out_of_range when the position is outside the grid.
    const Cell& cell_at(int column, int row) const;
    int cursor_column() const;
    int cursor_row() const;
    bool cursor_visible() const;
    const Style& style() const;
    bool bracketed_paste() const;
    bool alternate_screen_active() const;
    bool application_cursor_keys() const;
    const TerminalModes& modes() const;
    // First row of the scroll region (0 when it spans the screen).
    int scroll_top() const;

    // Absolute line coordinates: lines 0..scrollback_lines()-1 are history, followed by
    // the screen rows. line_cell returns a blank cell outside the stored lines.
    int scrollback_lines() const;
    Cell line_cell(int line, int column) const;
    std::int64_t scrollback_pushed_total() const;
    std::int64_t scrollback_trimmed_total() const;
    // Counts resizes that rebuilt the history (reflow). Observers drop selections and view offsets
    // when it changes, because absolute line numbers no longer mean the same content.
    std::int64_t reflow_count() const;

    // Shell integration (implemented in screen_prompts.cpp). mark_prompt remembers the cursor line
    // as the start of a prompt (OSC 133;A); it does nothing on the alternate screen. prompt_lines
    // gives the absolute lines of the remembered prompts, oldest first; prompts that left the
    // history and (after a reflow) all earlier prompts are gone.
    void mark_prompt();
    std::vector<int> prompt_lines() const;

    // Kitty keyboard protocol flags of the screen in use; the alternate screen has its own stack that
    // starts empty every time the alternate screen is entered or left (screen_alternate.cpp).
    KeyboardFlagsStack& keyboard_flags();
    const KeyboardFlagsStack& keyboard_flags() const;

    // Images shown in this screen and the size of one cell in pixels (set by the host so
    // image sizes can be converted to cells; the default is only used before the host knows).
    GraphicsState& graphics();
    const GraphicsState& graphics() const;
    // Reads files named by t=f / t=t graphics commands; without one such commands are refused.
    void set_graphics_file_reader(GraphicsFileReader reader);
    const GraphicsFileReader& graphics_file_reader() const;
    int cell_pixel_width() const;
    int cell_pixel_height() const;
    void set_cell_pixel_size(int width, int height);

    // Host events and hyperlinks (implemented in screen_host.cpp). Characters written while a
    // hyperlink is current carry its id; 0 ends the link. ring_bell counts a BEL.
    HostEvents& host_events();
    const HostEvents& host_events() const;
    HyperlinkTable& hyperlinks();
    const HyperlinkTable& hyperlinks() const;
    void set_current_hyperlink(std::uint32_t id);
    void ring_bell();

    // The colors of this screen: SGR color codes 30-37/90-97 (and 38;5;0-15) become these ANSI colors
    // when they are set, and OSC 10/11 queries report the default text and background colors.
    // Cells already written keep the colors they were written with.
    const Theme& theme() const;
    void set_theme(const Theme& theme);
    void set_style(const Style& style);
    void set_cursor_visible(bool visible);
    void set_bracketed_paste(bool enabled);
    void set_application_cursor_keys(bool enabled);

    // Mode switches (implemented in screen_modes.cpp). Turning autowrap off drops a pending wrap.
    // Turning origin mode on or off moves the cursor to the home position of the new origin.
    void set_autowrap(bool enabled);
    void set_origin_mode(bool enabled);
    void set_cursor_blink(bool enabled);
    void set_focus_reporting(bool enabled);
    // Turning a level off only counts when it is the level that is on (as xterm does).
    void set_mouse_tracking(MouseTracking level, bool enabled);
    void set_mouse_sgr(bool enabled);
    void set_synchronized_output(bool enabled);
    void set_application_keypad(bool enabled);
    void set_cursor_shape(CursorShape shape);
    // The cursor a program gets at the start, after a full reset and after DECSCUSR 0 (from the
    // user's config). Applies to the current cursor at once. Block and steady until set.
    void set_default_cursor(CursorShape shape, bool blink);
    void use_default_cursor();
    // Full reset (RIS, implemented in screen_reset.cpp): leaves the alternate screen, clears the
    // grid and images, homes the cursor and restores modes, style, scroll region and tab stops.
    // The scrollback is kept.
    void reset();
    // Like move_cursor_to, but row 0 is the top of the scroll region and the row stays inside it
    // while origin mode is on (CUP, HVP, VPA). Columns are not affected.
    void move_cursor_to_origin_relative(int row, int column);
    // Primary screen: rows marked as wrapped are re-wrapped to the new width together with the
    // scrollback and the cursor follows its character (implemented in screen_resize.cpp). The
    // alternate screen, a width below 2 and screens with images are cropped/padded instead.
    void resize(int columns, int rows);

    // Alternate screen (implemented in screen_alternate.cpp): a second, blank grid without
    // scrollback and with its own images. Entering keeps the cursor and style, resets the scroll
    // region and hides the primary grid, scrollback and images until leaving. Leaving discards
    // the alternate grid and its images. Both are no-ops when already in that state.
    void enter_alternate_screen();
    void leave_alternate_screen();

    // Text input (implemented in screen_text.cpp). Wide characters take two cells (wrapping first
    // when only one is left; dropped when autowrap is off and no room is left), combining marks
    // join the character before the cursor (a third mark on one cell is dropped), and writing
    // over half of a wide character blanks the other half.
    void put_codepoint(char32_t codepoint);

    // Cursor.
    void carriage_return();
    void line_feed();
    void reverse_index();
    void backspace();
    void tab();
    // Tab stops (implemented in screen_tabs.cpp). Moving stops at the first/last column when no
    // stop is left. clear_tab_stops: mode 0 clears the stop at the cursor, 3 clears all, others ignored.
    void tab_forward(int count);
    void tab_backward(int count);
    void set_tab_stop();
    void clear_tab_stops(int mode);
    void move_cursor_to(int row, int column);
    void move_cursor_by(int row_delta, int column_delta);
    void save_cursor();
    void restore_cursor();

    // Editing (implemented in screen_edit.cpp).
    void erase_display(int mode);
    void erase_line(int mode);
    void erase_characters(int count);
    // REP: prints the last printed character `count` more times (nothing before the first one).
    void repeat_last_character(int count);
    void insert_characters(int count);
    void delete_characters(int count);
    void insert_lines(int count);
    void delete_lines(int count);
    void scroll_up(int count);
    void scroll_down(int count);
    // Returns false and changes nothing unless 0 <= top < bottom < rows.
    bool set_scroll_region(int top, int bottom);

private:
    // Keeps images with their text when rows [top, bottom] move (negative `move_rows` = up).
    void move_images_with_rows(int top, int bottom, int move_rows, std::int64_t pushed_before);
    struct SavedCursor {
        int row = 0;
        int column = 0;
        Style style;
    };

    Cell& mutable_cell(int column, int row);
    void put_combining(char32_t mark);
    void put_wide(char32_t codepoint);
    void blank_other_half(int column, int row);
    bool reflow_primary(int columns, int rows);
    Cell blank_cell() const;
    int history_lines() const;
    void clear_cells(int row, int first_column, int last_column);
    // Rotates cells_ so that first_row_ is 0 again (before code that indexes cells_ directly).
    void normalize_rows();
    void shift_rows_up(int first_row, int last_row, int count);
    void shift_rows_down(int first_row, int last_row, int count);

    int columns_;
    int rows_;
    TabStops tab_stops_;
    char32_t last_codepoint_ = 0;
    int cursor_column_ = 0;
    int cursor_row_ = 0;
    bool wrap_pending_ = false;
    bool cursor_visible_ = true;
    bool bracketed_paste_ = false;
    bool application_cursor_keys_ = false;
    TerminalModes modes_;
    CursorShape default_cursor_shape_ = CursorShape::Block;
    bool default_cursor_blink_ = false;
    HostEvents host_events_;
    HyperlinkTable hyperlinks_;
    std::uint32_t current_hyperlink_ = 0;
    Scrollback scrollback_;
    int scroll_top_ = 0;
    int scroll_bottom_;
    Style style_;
    SavedCursor saved_cursor_;
    std::vector<Cell> cells_;
    // Row r of the screen is stored as physical row (r + first_row_) % rows_, so scrolling the whole
    // screen by one line moves no cells. Everything that reads cells_ directly calls normalize_rows() first.
    int first_row_ = 0;
    bool alternate_active_ = false;
    KeyboardFlagsStack primary_keyboard_flags_;
    KeyboardFlagsStack alternate_keyboard_flags_;
    std::vector<Cell> saved_primary_cells_;      // primary grid while alternate_active_
    GraphicsState saved_primary_graphics_;       // primary images while alternate_active_
    GraphicsState graphics_;
    GraphicsFileReader graphics_file_reader_;
    int cell_pixel_width_ = 8;
    int cell_pixel_height_ = 16;
    Theme theme_;
    std::int64_t reflow_count_ = 0;
    std::deque<std::int64_t> prompt_marks_;  // scrollback_trimmed_total + line at the time of the mark
};

}  // namespace witty
