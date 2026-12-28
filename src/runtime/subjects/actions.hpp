// Resolve actions against the live rulebook and the actors' actual assignments.
// Iteration runs on a private world so a refusal never publishes a partial turn.
#pragma once

#include "runtime/zones/collections.hpp"
#include "language/applications/value.hpp"

namespace strix {

const Transfer* assignedRoute(const World& world, const Operation& operation);

// Retain the exact inputs separately from the evidence a particular World returns.
struct ActionRequest {
    Operation operation;
    std::optional<InstanceId> subject = {};
    std::vector<Scalar> arguments = {};
};

Operation operation(const World& world, const std::string& address);
std::optional<Operation> iteratorAction(const World& world, const std::string& word);
Operation routeFor(const World& world, const Operation& action, const InstanceId& member);

} // namespace strix
