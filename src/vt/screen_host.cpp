// MODULE: vt/screen_host
// RESPONSIBILITY: Host events, hyperlink table and the current hyperlink of a Screen.
// DEPENDS ON: vt/screen.h
// EXPOSES: see screen.h (host events section)
#include "vt/screen.h"

namespace witty {

HostEvents& Screen::host_events() { return host_events_; }
const HostEvents& Screen::host_events() const { return host_events_; }
HyperlinkTable& Screen::hyperlinks() { return hyperlinks_; }
const HyperlinkTable& Screen::hyperlinks() const { return hyperlinks_; }
void Screen::set_current_hyperlink(std::uint32_t id) { current_hyperlink_ = id; }
void Screen::ring_bell() { ++host_events_.bell_count; }

}  // namespace witty
