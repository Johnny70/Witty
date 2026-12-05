// MODULE: ctl/logo_resource
// RESPONSIBILITY: Read the logo PNG that is linked into wittyctl.exe as a resource.
// DEPENDS ON: Win32, resources/resource_ids.h
// EXPOSES: load_logo_png
#pragma once

#include <string>

namespace witty {

// Copies the PNG file bytes into `bytes`. False (nothing logged here, the caller reports it) when the
// executable has no logo resource, for example in a test build.
bool load_logo_png(std::string& bytes);

}  // namespace witty
