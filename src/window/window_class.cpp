// MODULE: window/window_class
// RESPONSIBILITY: Implementation of register_window_class.
// DEPENDS ON: window/window_class.h, window/app_icon.h
// EXPOSES: see window_class.h
#include "window/window_class.h"

#include "window/app_icon.h"

namespace witty {

bool register_window_class(HINSTANCE instance, WNDPROC procedure) {
    WNDCLASSEXW existing = {};
    if (GetClassInfoExW(instance, kWindowClassName, &existing)) {
        return true;
    }
    WNDCLASSEXW window_class = {};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = procedure;
    window_class.hInstance = instance;
    window_class.hIcon = load_app_icon(instance, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON));
    window_class.hIconSm = load_app_icon(instance, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON));
    window_class.hCursor = LoadCursorW(nullptr, IDC_IBEAM);
    window_class.lpszClassName = kWindowClassName;
    return RegisterClassExW(&window_class) != 0;
}

}  // namespace witty
