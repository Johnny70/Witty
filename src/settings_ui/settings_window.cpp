// MODULE: settings_ui/settings_window
// RESPONSIBILITY: Implementation of the settings window.
// DEPENDS ON: settings_ui/settings_window.h, settings_ui/theme_gallery.h, settings_ui/theme_card.h, config/config_loader.h, log/log.h, window/app_icon.h
// EXPOSES: see settings_window.h
#include "settings_ui/settings_window.h"

#include <commctrl.h>

#include "config/config_loader.h"
#include "log/log.h"
#include "settings_ui/settings_editor.h"
#include "settings_ui/settings_layout.h"
#include "settings_ui/settings_list.h"
#include "settings_ui/theme_card.h"
#include "settings_ui/theme_gallery.h"
#include "window/app_icon.h"

// Version 6 of the common controls gives the list and buttons the current Windows look.
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace witty {

namespace {

constexpr wchar_t kSettingsClassName[] = L"WittySettingsWindow";
constexpr wchar_t kSettingsTitle[] = L"Witty settings";
constexpr UINT_PTR kReloadTimerId = 1;
constexpr UINT kReloadIntervalMilliseconds = 500;
constexpr int kStartWidth = 880;
constexpr int kStartHeight = 620;

bool register_settings_class(HINSTANCE instance, WNDPROC procedure) {
    WNDCLASSEXW window_class = {};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = procedure;
    window_class.hInstance = instance;
    window_class.hIcon = load_app_icon(instance, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON));
    window_class.hIconSm = load_app_icon(instance, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON));
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    window_class.lpszClassName = kSettingsClassName;
    if (RegisterClassExW(&window_class) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }
    return true;
}

}  // namespace

SettingsWindow::~SettingsWindow() {
    if (state_.window != nullptr) {
        DestroyWindow(state_.window);
    }
    if (state_.font != nullptr) {
        DeleteObject(state_.font);
    }
}

bool SettingsWindow::create(bool visible) {
    HINSTANCE instance = GetModuleHandleW(nullptr);
    if (!register_settings_class(instance, &SettingsWindow::window_procedure)) {
        log_error("settings_window", "window class could not be registered, error " + std::to_string(GetLastError()));
        return false;
    }
    int system_dpi = static_cast<int>(GetDpiForSystem());
    HWND window = CreateWindowExW(0, kSettingsClassName, kSettingsTitle, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                  CW_USEDEFAULT, CW_USEDEFAULT, MulDiv(kStartWidth, system_dpi, 96),
                                  MulDiv(kStartHeight, system_dpi, 96), nullptr, nullptr, instance, this);
    if (window == nullptr) {
        log_error("settings_window", "window could not be created, error " + std::to_string(GetLastError()));
        return false;
    }
    if (visible) {
        ShowWindow(window, SW_SHOW);
    }
    return true;
}

int SettingsWindow::run_message_loop() {
    MSG message = {};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (handle_key_before_dispatch(message)) {
            continue;
        }
        if (!IsDialogMessageW(state_.window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return static_cast<int>(message.wParam);
}

// Enter and Escape need their own meaning here; Tab and the arrow keys are left to IsDialogMessage.
bool SettingsWindow::handle_key_before_dispatch(const MSG& message) {
    if (message.message != WM_KEYDOWN) {
        return false;
    }
    if (message.hwnd == state_.edit && handle_edit_key(state_, static_cast<UINT>(message.wParam))) {
        return true;
    }
    if (message.wParam == VK_RETURN) {
        return true;  // no default button: Enter outside the text box does nothing
    }
    if (message.wParam == VK_ESCAPE && GetAncestor(message.hwnd, GA_ROOT) == state_.window) {
        if (message.hwnd == state_.search && GetWindowTextLengthW(state_.search) > 0) {
            SetWindowTextW(state_.search, L"");
        } else {
            PostMessageW(state_.window, WM_CLOSE, 0, 0);
        }
        return true;
    }
    return false;
}

LRESULT CALLBACK SettingsWindow::window_procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) {
        auto* creation = reinterpret_cast<CREATESTRUCTW*>(l);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
        auto* self = static_cast<SettingsWindow*>(creation->lpCreateParams);
        self->state_.window = window;
    }
    auto* self = reinterpret_cast<SettingsWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (self == nullptr) {
        return DefWindowProcW(window, message, w, l);
    }
    return self->handle_message(window, message, w, l);
}

LRESULT SettingsWindow::handle_message(HWND window, UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        case WM_CREATE:
            state_.dpi = static_cast<int>(GetDpiForWindow(state_.window));
            create_list_controls(state_);
            create_editor_controls(state_);
            create_theme_gallery(state_);
            apply_system_font(state_);
            reload_file(state_);
            show_search_results(state_);
            SetTimer(state_.window, kReloadTimerId, kReloadIntervalMilliseconds, nullptr);
            return 0;
        case WM_SIZE:
            layout_controls(state_, LOWORD(l), HIWORD(l));
            return 0;
        case WM_GETMINMAXINFO: {
            auto* limits = reinterpret_cast<MINMAXINFO*>(l);
            limits->ptMinTrackSize.x = MulDiv(kMinWindowWidth, state_.dpi, 96);
            limits->ptMinTrackSize.y = MulDiv(kMinWindowHeight, state_.dpi, 96);
            return 0;
        }
        case WM_DPICHANGED: {
            state_.dpi = HIWORD(w);
            const RECT* suggested = reinterpret_cast<const RECT*>(l);
            SetWindowPos(state_.window, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                         suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
            apply_system_font(state_);
            return 0;
        }
        case WM_COMMAND:
            on_command(LOWORD(w), HIWORD(w));
            return 0;
        case WM_NOTIFY:
            on_list_notification(*reinterpret_cast<const NMHDR*>(l));
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(w) != WA_INACTIVE) {
                refresh_theme_gallery(state_);  // theme files may have been added while another window was in front
            }
            return 0;
        case WM_DRAWITEM:
            if (static_cast<int>(w) == kGalleryId) {
                draw_theme_card(state_, *reinterpret_cast<const DRAWITEMSTRUCT*>(l));
                return TRUE;
            }
            if (static_cast<int>(w) == kSwatchId) {
                draw_swatch(state_, *reinterpret_cast<const DRAWITEMSTRUCT*>(l));
                return TRUE;
            }
            break;
        case WM_CTLCOLORSTATIC:
            if (reinterpret_cast<HWND>(l) == state_.message) {
                HDC context = reinterpret_cast<HDC>(w);
                SetTextColor(context, state_.message_is_error ? RGB(176, 0, 32) : GetSysColor(COLOR_WINDOWTEXT));
                SetBkColor(context, GetSysColor(COLOR_BTNFACE));
                return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
            }
            break;
        case WM_TIMER:
            if (w == kReloadTimerId && state_.watcher.changed()) {
                reload_file(state_);
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(state_.window);
            return 0;
        case WM_DESTROY:
            KillTimer(state_.window, kReloadTimerId);
            state_.window = nullptr;
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(window, message, w, l);
}

void SettingsWindow::on_command(int control_id, int code) {
    if (state_.updating) {
        return;
    }
    if (control_id == kSearchId && code == EN_CHANGE) {
        show_search_results(state_);
    } else if (control_id == kCategoriesId && code == LBN_SELCHANGE) {
        LRESULT position = SendMessageW(state_.categories, LB_GETCURSEL, 0, 0);
        if (position != LB_ERR) {
            {
                UpdateGuard guard(state_);
                SetWindowTextW(state_.search, L"");
            }
            show_category(state_, static_cast<int>(position));
        }
    } else if (control_id == kGalleryId || control_id == kThemesFolderId) {
        handle_gallery_command(state_, control_id, code);
    } else {
        handle_editor_command(state_, control_id, code);
    }
}

void SettingsWindow::on_list_notification(const NMHDR& header) {
    if (static_cast<int>(header.idFrom) != kListId || header.code != LVN_ITEMCHANGED || state_.updating) {
        return;
    }
    const auto& change = reinterpret_cast<const NMLISTVIEW&>(header);
    bool became_selected = (change.uNewState & LVIS_SELECTED) != 0 && (change.uOldState & LVIS_SELECTED) == 0;
    if (became_selected) {
        select_row(state_, change.iItem);
    }
}

int run_settings_window() {
    INITCOMMONCONTROLSEX controls = {sizeof(controls), ICC_LISTVIEW_CLASSES};
    if (!InitCommonControlsEx(&controls)) {
        log_error("settings_window", "common controls could not be initialised");
        return 1;
    }
    if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) {
        log_error("settings_window", "per-monitor dpi awareness could not be set, error " + std::to_string(GetLastError()));
    }
    SettingsWindow window(default_config_path());
    if (!window.create(true)) {
        return 1;
    }
    return window.run_message_loop();
}

}  // namespace witty
