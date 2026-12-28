// Let an embedding application bring its own host to the same prompt and inspector.
#pragma once

#include "application/host.hpp"

namespace strix {

void runTerminal(const Program& program, bool browser, HostProfile profile = standardHost());

} // namespace strix
