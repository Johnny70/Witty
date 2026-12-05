// MODULE: ctl/logo_resource
// RESPONSIBILITY: Implementation of load_logo_png.
// DEPENDS ON: ctl/logo_resource.h
// EXPOSES: see logo_resource.h
#include "ctl/logo_resource.h"

#include <windows.h>

#include "resources/resource_ids.h"

namespace witty {

bool load_logo_png(std::string& bytes) {
    HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(WITTY_LOGO_PNG), RT_RCDATA);
    if (resource == nullptr) {
        return false;
    }
    HGLOBAL loaded = LoadResource(nullptr, resource);
    DWORD size = SizeofResource(nullptr, resource);
    if (loaded == nullptr || size == 0) {
        return false;
    }
    const void* data = LockResource(loaded);
    if (data == nullptr) {
        return false;
    }
    bytes.assign(static_cast<const char*>(data), size);
    return true;
}

}  // namespace witty
