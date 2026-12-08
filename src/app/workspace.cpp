// MODULE: app/workspace
// RESPONSIBILITY: Implementation of Workspace.
// DEPENDS ON: app/workspace.h, app/start_directory.h
// EXPOSES: see workspace.h
#include "app/workspace.h"

#include "app/workspace_tab.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "app/start_directory.h"
#include "log/log.h"

namespace witty {

namespace {
}  // namespace

Workspace::Workspace(const Config& config, std::wstring shell_command, std::function<void()> wake)
    : config_(config), shell_command_(std::move(shell_command)), wake_(std::move(wake)) {}

Workspace::~Workspace() = default;

std::unique_ptr<Pane> Workspace::create_pane(int pane_id, const Rect& rect, const std::string& start_directory,
                                             const std::wstring& command, std::string& error) {
    int columns = std::max(1, static_cast<int>(static_cast<float>(rect.width) / cell_width_));
    int rows = std::max(1, static_cast<int>(static_cast<float>(rect.height) / cell_height_));
    auto pane = std::make_unique<Pane>(pane_id, columns, rows, config_.scrollback_lines,
                                       config_.theme, wake_);
    pane->session.set_cell_pixel_size(static_cast<int>(std::lround(cell_width_)), static_cast<int>(std::lround(cell_height_)));
    pane->session.set_default_cursor(config_.cursor_shape, config_.cursor_blink);
    if (!pane->session.start(command, checked_start_directory(start_directory), error)) {
        log_error("workspace", "shell could not be started: " + error);
        return nullptr;
    }
    return pane;
}

void Workspace::apply_layout(WorkspaceTab& tab) {
    if (tab.zoomed) {
        tab.rects = {{tab.focused_id, area_}};
    } else {
        tab.rects = tab.layout.compute(area_, kPaneGapPixels);
    }
    for (const PaneRect& placed : tab.rects) {
        Pane& pane = *tab.panes.at(placed.pane_id);
        int columns =
            std::max(1, static_cast<int>(static_cast<float>(placed.rect.width) / cell_width_));
        int rows =
            std::max(1, static_cast<int>(static_cast<float>(placed.rect.height) / cell_height_));
        const Screen& screen = pane.session.screen();
        if (columns != screen.columns() || rows != screen.rows()) {
            pane.session.resize(columns, rows);
            pane.interaction.on_screen_changed(pane.session.screen());
        }
    }
}

void Workspace::set_area(const Rect& area, float cell_width, float cell_height) {
    area_ = area;
    cell_width_ = cell_width;
    cell_height_ = cell_height;
    for (auto& tab : tabs_) {
        for (auto& entry : tab->panes) {
            entry.second->session.set_cell_pixel_size(static_cast<int>(std::lround(cell_width_)),
                                                      static_cast<int>(std::lround(cell_height_)));
        }
        apply_layout(*tab);
    }
}

void Workspace::apply_config(const Config& config) {
    config_ = config;
    for (auto& tab : tabs_) {
        for (auto& entry : tab->panes) {
            entry.second->session.set_theme(config_.theme);
            entry.second->session.set_default_cursor(config_.cursor_shape, config_.cursor_blink);
        }
    }
}

bool Workspace::open_tab(std::string& error, const std::string& start_directory) {
    return open_tab_running(shell_command_, start_directory, error);
}

void Workspace::set_welcome_command(std::wstring welcome_command) { welcome_command_ = std::move(welcome_command); }

bool Workspace::open_welcome_tab(std::string& error, const std::string& start_directory) {
    if (welcome_command_.empty()) {
        error = "the welcome screen is not available (cmd.exe or witty.exe path not usable)";
        log_error("workspace", error);
        return false;
    }
    return open_tab_running(welcome_command_, start_directory, error);
}

bool Workspace::open_exec_tab(const std::wstring& command, std::string& error, const std::string& start_directory) {
    return open_tab_running(command, start_directory, error);
}

bool Workspace::open_tab_running(const std::wstring& command, const std::string& start_directory, std::string& error) {
    int pane_id = next_pane_id_++;
    std::unique_ptr<Pane> pane = create_pane(pane_id, area_, start_directory, command, error);
    if (pane == nullptr) {
        return false;
    }
    auto tab = std::make_unique<WorkspaceTab>(pane_id);
    tab->panes[pane_id] = std::move(pane);
    apply_layout(*tab);
    tabs_.push_back(std::move(tab));
    active_tab_ = static_cast<int>(tabs_.size()) - 1;
    return true;
}

bool Workspace::split_focused(SplitDirection direction, std::string& error, const std::string& start_directory) {
    if (tabs_.empty()) {
        error = "no tab to split";
        return false;
    }
    WorkspaceTab& tab = *tabs_[static_cast<size_t>(active_tab_)];
    tab.zoomed = false;
    int new_id = next_pane_id_++;
    tab.layout.split(tab.focused_id, direction, new_id);
    Rect new_rect;
    for (const PaneRect& placed : tab.layout.compute(area_, kPaneGapPixels)) {
        if (placed.pane_id == new_id) {
            new_rect = placed.rect;
        }
    }
    std::unique_ptr<Pane> pane = create_pane(new_id, new_rect, start_directory, shell_command_, error);
    if (pane == nullptr) {
        tab.layout.remove(new_id);
        return false;
    }
    tab.panes[new_id] = std::move(pane);
    tab.focused_id = new_id;
    apply_layout(tab);
    return true;
}

bool Workspace::remove_pane(size_t tab_index, int pane_id) {
    WorkspaceTab& tab = *tabs_[tab_index];
    std::vector<int> order = tab.layout.pane_ids();
    if (!tab.layout.remove(pane_id)) {
        tabs_.erase(tabs_.begin() + static_cast<std::ptrdiff_t>(tab_index));
        if (static_cast<int>(tab_index) < active_tab_) {
            --active_tab_;
        }
        active_tab_ = std::clamp(active_tab_, 0, std::max(0, static_cast<int>(tabs_.size()) - 1));
        return true;
    }
    size_t position = static_cast<size_t>(std::find(order.begin(), order.end(), pane_id) -
                                          order.begin());
    tab.panes.erase(pane_id);
    if (tab.focused_id == pane_id) {
        std::vector<int> remaining = tab.layout.pane_ids();
        tab.focused_id = remaining[std::min(position, remaining.size() - 1)];
    }
    apply_layout(tab);
    return false;
}

void Workspace::close_focused_pane() {
    if (!tabs_.empty()) {
        remove_pane(static_cast<size_t>(active_tab_), tabs_[static_cast<size_t>(active_tab_)]->focused_id);
    }
}

}  // namespace witty
