// MODULE: vt/graphics/graphics_reply
// RESPONSIBILITY: Implementation of the reply helpers.
// DEPENDS ON: vt/graphics/graphics_reply.h
// EXPOSES: see graphics_reply.h
#include "vt/graphics/graphics_reply.h"

namespace witty {

ReplyTarget target_of(const GraphicsCommand& command) {
    return ReplyTarget{command.image_id, command.image_number, command.placement_id, command.quiet};
}

void send_reply(const ReplySink& reply, const ReplyTarget& target, const std::string& message) {
    bool is_ok = message == "OK";
    bool suppressed = target.quiet >= 2 || (is_ok && target.quiet >= 1);
    bool addressed = target.image_id != 0 || target.image_number != 0;
    if (suppressed || !addressed) {
        return;
    }
    std::string control = "i=" + std::to_string(target.image_id);
    if (target.image_number != 0) control += ",I=" + std::to_string(target.image_number);
    if (target.placement_id != 0) control += ",p=" + std::to_string(target.placement_id);
    reply("\x1b_G" + control + ";" + message + "\x1b\\");
}

void fail(Screen& screen, const ReplySink& reply, const ReplyTarget& target, const std::string& message) {
    screen.graphics().record_error(message);
    send_reply(reply, target, message);
}

}  // namespace witty
