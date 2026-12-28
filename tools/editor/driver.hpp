// An application may select its own session host without changing analysis,
// the client protocol or the standard Strix executable.
#pragma once

#include "application/host.hpp"
#include "application/project/project.hpp"

namespace strix::editor {

using ProfileFor = HostProfile (*)(const Project&);

int run(int argc, char** argv, ProfileFor profile = nullptr);

} // namespace strix::editor
