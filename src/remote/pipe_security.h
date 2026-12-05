// MODULE: remote/pipe_security
// RESPONSIBILITY: Build the access rule that lets only the current user open the remote control pipe.
// DEPENDS ON: Win32, log/log.h
// EXPOSES: current_user_only_sddl
#pragma once

#include <string>

namespace witty {

// Fills `sddl` with a protected DACL granting full access to the user of this process only.
// Returns false (and logs) when the user cannot be determined.
bool current_user_only_sddl(std::wstring& sddl);

}  // namespace witty
