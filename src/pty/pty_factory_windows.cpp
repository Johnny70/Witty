// MODULE: pty/pty_factory_windows
// RESPONSIBILITY: Create the Windows pty for create_pty().
// DEPENDS ON: pty/pty.h, pty/conpty.h
// EXPOSES: create_pty
#include "pty/conpty.h"
#include "pty/pty.h"

namespace witty {

std::unique_ptr<Pty> create_pty() { return std::make_unique<ConPty>(); }

}  // namespace witty
