// MODULE: vt/graphics/graphics_reply
// RESPONSIBILITY: Build and send replies of the Kitty graphics protocol and record errors.
// DEPENDS ON: vt/screen.h, vt/csi_sequence.h (ReplySink), vt/graphics/graphics_command.h
// EXPOSES: ReplyTarget, target_of, send_reply, fail
#pragma once

#include <string>

#include "vt/csi_sequence.h"
#include "vt/graphics/graphics_command.h"
#include "vt/screen.h"

namespace witty {

// What a reply is about: i=<id>, plus I=<number> and p=<placement> when the application gave them.
struct ReplyTarget {
    int image_id = 0;
    int image_number = 0;
    int placement_id = 0;
    int quiet = 0;
};

ReplyTarget target_of(const GraphicsCommand& command);

// Replies are only sent to applications that identified the image (anything else would show up
// as stray typed input in the shell) and respect q=1 / q=2.
void send_reply(const ReplySink& reply, const ReplyTarget& target, const std::string& message);

// Records `message` in the screen's error list and replies with it.
void fail(Screen& screen, const ReplySink& reply, const ReplyTarget& target, const std::string& message);

}  // namespace witty
