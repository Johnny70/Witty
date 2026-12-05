// MODULE: vt/parser
// RESPONSIBILITY: Implementation of the VT byte-stream state machine.
// DEPENDS ON: vt/parser.h, vt/csi_dispatch.h
// EXPOSES: see parser.h
#include "vt/parser.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "vt/control_codes.h"
#include "vt/csi_dispatch.h"
#include "vt/graphics/graphics_handler.h"
#include "vt/osc_handler.h"

namespace witty {

namespace {

constexpr int kMaxParameterValue = 65535;
const std::string kGraphicsOscPrefix = "7777;";
constexpr size_t kMaxApcBytes = 8u * 1024u * 1024u;  // larger images must be sent in chunks

}  // namespace

Parser::Parser(Screen& screen, ReplySink reply) : screen_(screen), reply_(std::move(reply)) {}

void Parser::feed(const std::string& bytes) {
    for (char character : bytes) {
        feed_byte(static_cast<std::uint8_t>(character));
    }
    screen_.graphics().prune(screen_.scrollback_trimmed_total());
}

void Parser::feed_byte(std::uint8_t byte) {
    switch (state_) {
        case State::Ground: feed_ground(byte); break;
        case State::Escape: feed_escape(byte); break;
        case State::EscapeIntermediate: state_ = State::Ground; break;
        case State::Csi: feed_csi(byte); break;
        case State::String: feed_string(byte); break;
        case State::StringEscape: feed_string_escape(byte); break;
    }
}

void Parser::feed_ground(std::uint8_t byte) {
    if (byte == kEscape) {
        state_ = State::Escape;
    } else if (byte < 0x20 || byte == 0x7F) {
        execute_control(byte);
    } else {
        std::vector<char32_t> codepoints;
        decoder_.feed(byte, codepoints);
        for (char32_t codepoint : codepoints) {
            screen_.put_codepoint(codepoint);
        }
    }
}

void Parser::start_csi() {
    state_ = State::Csi;
    csi_ = CsiSequence{};
    current_parameter_ = -1;
    current_after_colon_ = false;
}

void Parser::finish_csi_parameter() {
    csi_.params.push_back(current_parameter_);
    csi_.after_colon.push_back(current_after_colon_);
    current_parameter_ = -1;
    current_after_colon_ = false;
}

void Parser::feed_csi(std::uint8_t byte) {
    if (byte == kEscape) {
        state_ = State::Escape;
    } else if (byte >= '0' && byte <= '9') {
        int digit = byte - '0';
        int base = current_parameter_ < 0 ? 0 : current_parameter_;
        current_parameter_ = std::min(base * 10 + digit, kMaxParameterValue);
    } else if (byte == ';' || byte == ':') {
        finish_csi_parameter();
        current_after_colon_ = byte == ':';
    } else if (byte >= '<' && byte <= '?') {
        csi_.private_marker = static_cast<char>(byte);
    } else if (byte >= 0x20 && byte <= 0x2F) {
        csi_.intermediate = static_cast<char>(byte);
    } else if (byte >= 0x40 && byte <= 0x7E) {
        if (!csi_.params.empty() || current_parameter_ >= 0) {
            finish_csi_parameter();
        }
        csi_.final_byte = static_cast<char>(byte);
        state_ = State::Ground;
        dispatch_csi(screen_, csi_, reply_);
    }
}

void Parser::feed_string(std::uint8_t byte) {
    if (byte == kBell) {
        state_ = State::Ground;
        finish_apc();
    } else if (byte == kEscape) {
        state_ = State::StringEscape;
    } else if (string_is_apc_) {
        if (apc_text_.size() < kMaxApcBytes) {
            apc_text_.push_back(static_cast<char>(byte));
        } else {
            apc_overflowed_ = true;
        }
    }
}

void Parser::feed_string_escape(std::uint8_t byte) {
    state_ = State::Ground;
    if (byte == '\\') {
        finish_apc();
    } else {
        string_is_apc_ = false;
        string_is_osc_ = false;
        feed_escape(byte);
    }
}

// APC strings are Kitty graphics commands. ConPTY removes APC strings but passes OSC strings
// through, so the same command is also accepted as OSC 7777 ; <control data> ; <payload> (the cursor never moves).
void Parser::finish_apc() {
    if (!string_is_apc_) {
        return;
    }
    string_is_apc_ = false;
    std::string command_text = apc_text_;
    if (string_is_osc_) {
        string_is_osc_ = false;
        bool is_graphics = apc_text_.compare(0, kGraphicsOscPrefix.size(), kGraphicsOscPrefix) == 0;
        if (!is_graphics) {
            if (!apc_overflowed_) {
                handle_osc(screen_, apc_text_, reply_);
            }
            apc_text_.clear();
            return;
        }
        std::string body = apc_text_.substr(kGraphicsOscPrefix.size());
        // ConPTY does not know about images, so it never moves its own cursor for them: the
        // client prints the newlines, and the cursor must stay where ConPTY believes it is.
        size_t separator = body.find(';');
        std::string control = body.substr(0, separator);
        std::string payload = separator == std::string::npos ? "" : body.substr(separator);
        command_text = "G" + control + (control.empty() ? "" : ",") + "C=1" + payload;
    }
    if (apc_overflowed_) {
        screen_.graphics().pending() = PendingTransmission{};
        screen_.graphics().record_error("EFBIG:graphics command larger than 8 MiB, send it in chunks");
    } else {
        handle_graphics_apc(screen_, command_text, reply_);
    }
    apc_text_.clear();
}

}  // namespace witty
