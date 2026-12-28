// Keep the possible values of each open position separate. A complete
// combination is only a candidate until the ordinary preview accepts it.
#pragma once

#include "discovery/operations/match.hpp"

namespace strix::actions {

struct Domain {
    const World& world;
    Operation operation;
    std::vector<std::optional<InstanceId>> subjects;
    std::vector<std::vector<Scalar>> arguments;

    std::size_t arity() const;
    bool visit(const Accepted& accept, const Rejected& reject, Projection scope) const;
};

Domain domain(const World& world, const Pattern& pattern);

} // namespace strix::actions
