// MODULE: pty/pty_factory_posix
// RESPONSIBILITY: Create the POSIX pty for create_pty().
// DEPENDS ON: pty/pty.h, pty/posix_pty.h
// EXPOSES: create_pty
#include "pty/posix_pty.h"
#include "pty/pty.h"

namespace witty {

std::unique_ptr<Pty> create_pty() { return std::make_unique<PosixPty>(); }

}  // namespace witty
