// MODULE: app/workspace
// RESPONSIBILITY: All tabs and panes of the window: create, split, close, focus, size and output.
// DEPENDS ON: app/pane.h, layout/split_layout.h, config/config.h, session/session_file.h
// EXPOSES: TabInfo, PlacedPane, Workspace
#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "app/pane.h"
#include "config/config.h"
#include "layout/split_layout.h"
#include "session/session_file.h"

namespace witty {

struct WorkspaceTab;  // defined in app/workspace_tab.h

constexpr int kPaneGapPixels = 6;

// What a tab looks like from outside (remote `ls`).
struct TabInfo {
    std::string title;
    bool active = false;
    int focused_pane_id = 0;
    LayoutShape layout;
};

struct PlacedPane {
    Pane* pane = nullptr;
    Rect rect;  // pixels in the window
    bool focused = false;
};

// UI thread only. `wake` is called from reader threads and must only post a message.
class Workspace {
public:
    Workspace(const Config& config, std::wstring shell_command, std::function<void()> wake);
    ~Workspace();

    // The pixel area below the tab bar. Resizes every pane (all tabs) to fit.
    void set_area(const Rect& area, float cell_width, float cell_height);
    // Takes over `config` for new panes and applies its theme and default cursor to every open pane.
    void apply_config(const Config& config);

    // These return false and fill `error` when the shell cannot be started.
    // `start_directory` is a folder for the new shell (UTF-8); empty, refused or missing = the default folder.
    bool open_tab(std::string& error, const std::string& start_directory = "");
    // A new tab whose shell is started behind the welcome screen (see app/welcome_command.h).
    // False with `error` filled when no welcome command is set or the shell cannot be started.
    bool open_welcome_tab(std::string& error, const std::string& start_directory = "");
    // A new tab that runs `command` instead of the usual shell (see CommandLine::exec_command).
    // False with `error` filled when it cannot be started.
    bool open_exec_tab(const std::wstring& command, std::string& error, const std::string& start_directory = "");
    // The command line that shows the welcome screen and then runs the shell; empty = not available.
    void set_welcome_command(std::wstring welcome_command);
    bool has_welcome_command() const { return !welcome_command_.empty(); }
    bool split_focused(SplitDirection direction, std::string& error, const std::string& start_directory = "");

    // Closing the last pane of a tab closes the tab.
    void close_focused_pane();
    void select_tab(int index);
    void select_tab_relative(int step);   // wraps around
    void focus_pane_relative(int step);   // wraps around, within the active tab
    Pane* focus_pane_at(int x, int y);    // nullptr when no pane is there

    // Tab editing (workspace_tabs.cpp).
    void close_tab(int index);                    // stops every shell in it
    void move_tab(int from_index, int to_index);  // the tab keeps its panes; the active tab stays active
    void set_tab_title(int index, const std::string& title);  // empty = back to the program's title
    // Takes the focused pane out of its split into a new tab. False when it is the only pane.
    bool move_focused_pane_to_new_tab();

    // By id (workspace_by_id.cpp). Each returns false when no pane has that id (or, for resize_pane, when
    // there is no split of that axis around it). focus_pane also switches to the pane's tab.
    bool focus_pane(int pane_id);
    bool resize_pane(int pane_id, SplitDirection axis, float delta);
    TabInfo tab_info(int index) const;  // an empty TabInfo for an unknown index

    // Layout editing (workspace_layout.cpp), all on the active tab.
    // Makes the focused pane wider (axis Right) or taller (axis Down) by `delta` of its split.
    void resize_focused(SplitDirection axis, float delta);
    void cycle_layout();                  // arranges all panes as the next LayoutKind (also ends zoom)
    void toggle_zoom();                   // focused pane fills the area / back to the layout
    void swap_focused(int step);          // trades places with the next (+1) or previous (-1) pane
    // Dragging the gap between two panes. begin returns false when (x, y) is not on a gap.
    bool begin_divider_drag(int x, int y);
    void drag_divider_to(int x, int y);
    void end_divider_drag();
    bool dragging_divider() const;

    // Session (workspace_session.cpp). capture_session describes all tabs: names, splits and the folder
    // each shell last reported with OSC 7. restore_session adds the tabs of `session` after the existing
    // ones, starting a new shell in each saved folder, and returns how many tabs it made (less than
    // session.tabs.size() with `error` filled when a shell could not start). The tab that was active
    // in the session becomes active.
    SavedSession capture_session() const;
    int restore_session(const SavedSession& session, std::string& error);
    // The folder (UTF-8 drive path with '/') the focused pane's shell last reported with OSC 7; "" when unknown.
    std::string active_folder() const;

    // Moves queued shell output into the screens and removes panes whose shell ended.
    // Returns true when something on screen changed.
    bool process_output();
    void stop_all();

    // Title set by the focused pane of tab `index` (OSC 0/2); empty when none was set.
    std::string tab_title(int index) const;
    // Hands over (and clears) the clipboard text a program asked to write (OSC 52), if any.
    std::optional<std::string> take_clipboard_write();
    // Hands over (and clears) how many bells rang in any pane since the last call.
    int take_bell_count();

    bool empty() const;
    int tab_count() const;
    int active_tab() const;
    const Theme& theme() const;
    Pane* focused_pane() const;
    Pane* find_pane(int pane_id) const;
    std::vector<PlacedPane> placed_panes() const;  // active tab only

private:
    std::unique_ptr<Pane> create_pane(int pane_id, const Rect& rect, const std::string& start_directory,
                                      const std::wstring& command, std::string& error);
    bool open_tab_running(const std::wstring& command, const std::string& start_directory, std::string& error);
    void apply_layout(WorkspaceTab& tab);
    WorkspaceTab* active_tab_data();
    // Returns true when the whole tab was removed because it had no other pane.
    bool remove_pane(size_t tab_index, int pane_id);

    Config config_;
    std::wstring shell_command_;
    std::wstring welcome_command_;
    std::function<void()> wake_;
    Rect area_;
    float cell_width_ = 1.0f;
    float cell_height_ = 1.0f;
    int next_pane_id_ = 1;
    int active_tab_ = 0;
    int dragged_divider_id_ = -1;  // -1 = no drag
    std::vector<std::unique_ptr<WorkspaceTab>> tabs_;
};

}  // namespace witty
