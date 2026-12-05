// MODULE: remote/remote_arguments
// RESPONSIBILITY: Implementation of read_argument.
// DEPENDS ON: remote/remote_arguments.h, remote/text_escapes.h, text/percent_codec.h
// EXPOSES: see remote_arguments.h
#include "remote/remote_arguments.h"

#include <cstdlib>

#include "remote/text_escapes.h"
#include "text/percent_codec.h"

namespace witty {

namespace {

constexpr int kMaxResizePercent = 90;

bool starts_with(const std::string& text, const std::string& prefix) { return text.compare(0, prefix.size(), prefix) == 0; }

bool parse_positive_int(const std::string& text, int& value) {
    if (text.empty() || text.size() > 6) {
        return false;
    }
    for (char digit : text) {
        if (digit < '0' || digit > '9') {
            return false;
        }
    }
    value = std::atoi(text.c_str());
    return value > 0;
}

bool parse_signed_percent(const std::string& text, int& value) {
    bool negative = !text.empty() && text[0] == '-';
    int magnitude = 0;
    if (!parse_positive_int(negative ? text.substr(1) : text, magnitude) || magnitude > kMaxResizePercent) {
        return false;
    }
    value = negative ? -magnitude : magnitude;
    return true;
}

unsigned read_pane(const std::string& value, RemoteRequest& request, std::string& error) {
    if (!parse_positive_int(value, request.pane_id)) {
        error = "pane must be a positive number";
        return 0;
    }
    return ArgumentBit::kPane;
}

unsigned read_index(const std::string& value, RemoteRequest& request, std::string& error) {
    if (!parse_positive_int(value, request.tab_index)) {
        error = "index must be a positive number";
        return 0;
    }
    return ArgumentBit::kIndex;
}

unsigned read_amount(const std::string& value, RemoteRequest& request, std::string& error) {
    if (!parse_signed_percent(value, request.amount_percent)) {
        error = "amount must be a percent from -90 to 90, not 0";
        return 0;
    }
    return ArgumentBit::kAmount;
}

unsigned read_extent(const std::string& value, RemoteRequest& request, std::string& error) {
    if (value == "screen") {
        request.extent = TextExtent::Screen;
    } else if (value == "scrollback") {
        request.extent = TextExtent::Scrollback;
    } else if (value == "all") {
        request.extent = TextExtent::All;
    } else {
        error = "extent must be screen, scrollback or all";
        return 0;
    }
    return ArgumentBit::kExtent;
}

unsigned read_axis(const std::string& value, RemoteRequest& request, std::string& error) {
    if (value == "right") {
        request.axis = SplitDirection::Right;
    } else if (value == "down") {
        request.axis = SplitDirection::Down;
    } else {
        error = "axis must be right or down";
        return 0;
    }
    return ArgumentBit::kAxis;
}

unsigned read_where(const std::string& value, RemoteRequest& request, std::string& error) {
    if (value == "tab") {
        request.place = LaunchPlace::Tab;
    } else if (value == "right") {
        request.place = LaunchPlace::Right;
    } else if (value == "down") {
        request.place = LaunchPlace::Down;
    } else {
        error = "where must be tab, right or down";
        return 0;
    }
    return ArgumentBit::kWhere;
}

unsigned read_cwd(const std::string& value, RemoteRequest& request, std::string& error) {
    if (value.empty() || !percent_decode(value, request.cwd)) {
        error = "cwd must be a folder with spaces and other special characters written as %HH";
        return 0;
    }
    return ArgumentBit::kCwd;
}

}  // namespace

bool takes_rest_of_line(const std::string& token) { return starts_with(token, "text=") || starts_with(token, "keys="); }

unsigned read_argument(const std::string& token, RemoteRequest& request, std::string& error) {
    size_t equals = token.find('=');
    if (equals == std::string::npos) {
        error = "argument without '=': " + token.substr(0, 40);
        return 0;
    }
    std::string name = token.substr(0, equals);
    std::string value = token.substr(equals + 1);
    if (name == "pane") return read_pane(value, request, error);
    if (name == "index") return read_index(value, request, error);
    if (name == "amount") return read_amount(value, request, error);
    if (name == "extent") return read_extent(value, request, error);
    if (name == "axis") return read_axis(value, request, error);
    if (name == "where") return read_where(value, request, error);
    if (name == "cwd") return read_cwd(value, request, error);
    if (name == "text") {
        return decode_text_escapes(value, request.text, error) ? ArgumentBit::kText : 0;
    }
    if (name == "keys") {
        if (value.empty()) {
            error = "keys= is empty";
            return 0;
        }
        request.keys = value;
        return ArgumentBit::kKeys;
    }
    error = "unknown argument: " + name.substr(0, 40);
    return 0;
}

}  // namespace witty
