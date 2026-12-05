// MODULE: window/app_icon
// RESPONSIBILITY: Load the application icon from the resources of the running executable.
// DEPENDS ON: Win32, resources/resource_ids.h
// EXPOSES: load_app_icon
#pragma once

#include <windows.h>

#include "resources/resource_ids.h"

namespace witty {

// Resource id of the icon in src/resources/witty.rc.
inline constexpr int kAppIconResourceId = WITTY_APP_ICON;

// Returns the icon in the requested size, or nullptr when the executable has no icon resource
// (tests and wittyctl). The handle is shared and must not be destroyed.
inline HICON load_app_icon(HINSTANCE instance, int width, int height) {
    HANDLE icon = LoadImageW(instance, MAKEINTRESOURCEW(kAppIconResourceId), IMAGE_ICON, width, height, LR_SHARED);
    return static_cast<HICON>(icon);
}

}  // namespace witty
