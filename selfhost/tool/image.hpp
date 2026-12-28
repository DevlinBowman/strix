// Expose the linked compiler in the same format as a checked user program.
#pragma once

#include "program.hpp"

namespace bootstrap {

strix::Ordered compilerGraph();
Program buildFromImage(const strix::Ordered& embedded, const Sources& sources, bool verifyRebuild);

} // namespace bootstrap
