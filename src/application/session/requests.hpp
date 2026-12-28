// Reserve authored views for Inspection while the World handles ordinary requests.
#pragma once

#include "application/session/session.hpp"

namespace strix::session {

std::optional<Result> inspectInput(const World& world, const Binding& input);

} // namespace strix::session
