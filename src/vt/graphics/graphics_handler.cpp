// MODULE: vt/graphics/graphics_handler
// RESPONSIBILITY: Implementation of handle_graphics_apc.
// DEPENDS ON: vt/graphics/graphics_handler.h, graphics_reply.h, graphics_delete.h
// EXPOSES: see graphics_handler.h
#include "vt/graphics/graphics_handler.h"

#include <utility>

#include "vt/graphics/base64.h"
#include "vt/graphics/graphics_command.h"
#include "vt/graphics/graphics_decoder.h"
#include "vt/graphics/graphics_delete.h"
#include "vt/graphics/graphics_placement.h"
#include "vt/graphics/graphics_reply.h"

namespace witty {

namespace {

constexpr size_t kMaxPendingPayloadBytes = kMaxImageBytes / 3 * 4 + 8;

bool place_image(Screen& screen, const GraphicsCommand& command, int image_id, std::string& error) {
    std::shared_ptr<const Image> image = screen.graphics().find_image(image_id);
    if (image == nullptr) {
        error = "ENOENT:image not found";
        return false;
    }
    Placement placement;
    if (!build_placement(command, image, screen, placement, error)) {
        return false;
    }
    if (!screen.graphics().add_placement(placement)) {
        error = "ENOSPC:too many placements";
        return false;
    }
    if (command.cursor_policy != 1) {
        advance_cursor_past(screen, placement);
    }
    return true;
}

constexpr size_t kMaxFilePathBytes = 1024;

// t=f / t=t: the payload is the base64 path of a file; the host reads it (and may refuse it).
bool decode_file_image(Screen& screen, const GraphicsCommand& command, const std::string& payload, Image& image,
                       std::string& error) {
    std::string path;
    if (!decode_base64(payload, path) || path.empty() || path.size() > kMaxFilePathBytes ||
        path.find('\0') != std::string::npos) {
        error = "EINVAL:the payload is not a valid base64 file path";
        return false;
    }
    if (!screen.graphics_file_reader()) {
        error = "EPERM:file transmission is not available";
        return false;
    }
    std::string bytes;
    if (!screen.graphics_file_reader()(path, command.medium == 't', bytes, error)) {
        return false;
    }
    return decode_image_bytes(command, std::move(bytes), image, error);
}

void finish_transmission(Screen& screen, const GraphicsCommand& command, const std::string& payload,
                         const ReplySink& reply) {
    ReplyTarget target = target_of(command);
    Image image;
    std::string error;
    bool decoded = command.medium == 'd' ? decode_image(command, payload, image, error)
                                         : decode_file_image(screen, command, payload, image, error);
    if (!decoded) {
        fail(screen, reply, target, error);
        return;
    }
    if (command.action == 'q') {
        send_reply(reply, target, "OK");
        return;
    }
    GraphicsState& state = screen.graphics();
    image.id = command.image_id != 0 ? command.image_id : state.allocate_image_id();
    if (command.image_number != 0) {
        state.remember_image_number(command.image_number, image.id);
        target.image_id = image.id;
    }
    if (!state.store_image(image)) {
        fail(screen, reply, target, "ENOSPC:image memory limit reached");
        return;
    }
    if (command.action == 'T' && !place_image(screen, command, image.id, error)) {
        fail(screen, reply, target, error);
        return;
    }
    send_reply(reply, target, "OK");
}

void transmit(Screen& screen, const GraphicsCommand& command, const ReplySink& reply) {
    if (command.medium != 'd' && command.medium != 'f' && command.medium != 't') {
        fail(screen, reply, target_of(command), "EINVAL:medium (t) must be d, f or t");
        return;
    }
    if (command.medium != 'd' && command.more_chunks == 1) {
        fail(screen, reply, target_of(command), "EINVAL:file media cannot be sent in chunks");
        return;
    }
    if (command.more_chunks == 1) {
        PendingTransmission& pending = screen.graphics().pending();
        pending.active = true;
        pending.first = command;
        pending.payload = command.payload;
        return;
    }
    finish_transmission(screen, command, command.payload, reply);
}

void continue_transmission(Screen& screen, const GraphicsCommand& chunk, const ReplySink& reply) {
    PendingTransmission& pending = screen.graphics().pending();
    pending.payload += chunk.payload;
    if (pending.payload.size() > kMaxPendingPayloadBytes) {
        ReplyTarget target = target_of(pending.first);
        pending = PendingTransmission{};
        fail(screen, reply, target, "EFBIG:payload too large");
        return;
    }
    if (chunk.more_chunks == 1) {
        return;
    }
    GraphicsCommand first = pending.first;
    std::string payload = std::move(pending.payload);
    pending = PendingTransmission{};
    finish_transmission(screen, first, payload, reply);
}

void put(Screen& screen, const GraphicsCommand& command, const ReplySink& reply) {
    GraphicsCommand resolved = command;
    if (resolved.image_id == 0) {
        resolved.image_id = screen.graphics().image_id_for_number(command.image_number);
    }
    ReplyTarget target = target_of(command);
    target.image_id = resolved.image_id;
    std::string error;
    if (!place_image(screen, resolved, resolved.image_id, error)) {
        fail(screen, reply, target, error);
        return;
    }
    send_reply(reply, target, "OK");
}

}  // namespace

void handle_graphics_apc(Screen& screen, const std::string& apc_text, const ReplySink& reply) {
    if (apc_text.empty() || apc_text[0] != 'G') {
        return;
    }
    GraphicsCommand command;
    std::string error;
    if (!parse_graphics_command(apc_text.substr(1), command, error)) {
        screen.graphics().pending() = PendingTransmission{};
        fail(screen, reply, ReplyTarget{}, "EINVAL:" + error);
        return;
    }
    if (screen.graphics().pending().active) {
        continue_transmission(screen, command, reply);
        return;
    }
    switch (command.action) {
        case 't':
        case 'T': transmit(screen, command, reply); break;
        case 'q': finish_transmission(screen, command, command.payload, reply); break;
        case 'p': put(screen, command, reply); break;
        case 'd': delete_graphics(screen, command, reply); break;
        default: fail(screen, reply, target_of(command), "EINVAL:unsupported action"); break;
    }
}

}  // namespace witty
