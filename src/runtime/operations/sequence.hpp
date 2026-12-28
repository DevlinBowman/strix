// Observe the consequences of each request without giving an observer write
// access to the staged World. A snapshot can answer questions and host another search.
#pragma once

#include "runtime/world.hpp"

namespace strix::actions {

using After = std::function<void(World, const Invocation&)>;

std::vector<Invocation> sequence(World& world, const std::vector<ActionRequest>& steps,
                                 Execution mode, const After& after = {});

} // namespace strix::actions
