// MODULE: vt/parser
// RESPONSIBILITY: State machine turning a VT/xterm byte stream into Screen operations.
// DEPENDS ON: vt/screen.h, vt/csi_sequence.h, vt/utf8_decoder.h
// EXPOSES: Parser
#pragma once

#include <cstdint>
#include <string>

#include "vt/csi_sequence.h"
#include "vt/screen.h"
#include "vt/utf8_decoder.h"

namespace witty {

// Handles C0 controls, printable UTF-8 text, ESC D/E/H/M/7/8/=/>/c, CSI sequences and hands OSC strings to osc_handler.h and swallows
// DCS strings. APC strings go to the Kitty graphics handler. `screen` must outlive the parser.
class Parser {
public:
    Parser(Screen& screen, ReplySink reply);

    void feed(const std::string& bytes);

private:
    enum class State { Ground, Escape, EscapeIntermediate, Csi, String, StringEscape };

    void feed_byte(std::uint8_t byte);
    void feed_ground(std::uint8_t byte);
    void feed_escape(std::uint8_t byte);
    void feed_csi(std::uint8_t byte);
    void feed_string(std::uint8_t byte);
    void feed_string_escape(std::uint8_t byte);
    void execute_control(std::uint8_t byte);
    void start_csi();
    void finish_csi_parameter();
    void finish_apc();

    Screen& screen_;
    ReplySink reply_;
    Utf8Decoder decoder_;
    State state_ = State::Ground;
    CsiSequence csi_;
    int current_parameter_ = -1;
    bool current_after_colon_ = false;  // the parameter being read follows a ':'
    bool string_is_apc_ = false;  // true while collecting an APC or graphics OSC string
    bool string_is_osc_ = false;
    bool apc_overflowed_ = false;
    std::string apc_text_;
};

}  // namespace witty
