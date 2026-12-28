// Return inferred bounds and possible effects without evaluating a concrete transition.
#pragma once

#include "discovery/expressions/bounds.hpp"
#include "language/universe/roles.hpp"

namespace strix::strata {

struct Consequences {
    expression::Bounds before;
    std::optional<expression::Bounds> after;
    std::vector<std::string> preserved;
    std::vector<Impact> possible;
};

} // namespace strix::strata
