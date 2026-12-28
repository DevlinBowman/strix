// Compile a document against selected Universe contracts without starting a World.
#pragma once

#include "language/program.hpp"

namespace strix {

Program compile(Document source, UniverseSource universe = {},
                std::map<std::string, Annotations> bindingNotes = {});

} // namespace strix
