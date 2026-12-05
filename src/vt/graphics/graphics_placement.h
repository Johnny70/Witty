// MODULE: vt/graphics/graphics_placement
// RESPONSIBILITY: Compute where and how large an image is shown, and move the cursor past it.
// DEPENDS ON: vt/screen.h, vt/graphics/graphics_command.h, vt/graphics/image.h
// EXPOSES: build_placement, advance_cursor_past
#pragma once

#include <memory>
#include <string>

#include "vt/graphics/graphics_command.h"
#include "vt/graphics/image.h"
#include "vt/screen.h"

namespace witty {

// Anchors the placement at the cursor. Fails (with a protocol error text in `error`) when the
// crop rectangle lies outside the image.
bool build_placement(const GraphicsCommand& command, const std::shared_ptr<const Image>& image,
                     const Screen& screen, Placement& placement, std::string& error);

// Kitty moves the cursor to the last row of the image, right of its last column.
void advance_cursor_past(Screen& screen, const Placement& placement);

}  // namespace witty
