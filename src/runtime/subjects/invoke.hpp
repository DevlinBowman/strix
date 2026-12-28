// Invoke a single action or an ordered batch independently of the host's output and history.
#pragma once

#include "runtime/world.hpp"

namespace strix {

InstanceId subjectId(const World& world, const std::string& name);
using RouteObserver = std::function<void(const Operation&)>;
std::optional<std::vector<Invocation>> execute(World& world, Request& query, const Binding& entry,
                                               Execution mode, const RouteObserver& routed);

} // namespace strix
