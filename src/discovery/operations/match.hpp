// Match complete requests by previewing them in one World. Consumers may stop
// after one answer or one answer per subject without weakening the decision.
#pragma once

#include "runtime/world.hpp"

#include <utility>

namespace strix::actions {

// Open positions belong to a question. Only a complete ActionRequest can be
// previewed or applied, and a retained request can be checked in a later World.
struct Pattern {
    Operation operation;
    std::optional<InstanceId> subject;
    std::vector<std::optional<Scalar>> arguments;

    Pattern(Operation operation, std::optional<InstanceId> subject = {},
            std::vector<std::optional<Scalar>> arguments = {})
        : operation(std::move(operation)), subject(std::move(subject)), arguments(std::move(arguments)) {}

    Pattern(const ActionRequest& input)
        : operation(input.operation), subject(input.subject), arguments(input.arguments.begin(), input.arguments.end()) {}
};

enum class Visit { next, nextSubject, stop };
using Accepted = std::function<Visit(const ActionRequest&, const Invocation&)>;
using Rejected = std::function<void(const ActionRequest&, const Failure&)>;

// An omitted consumer asks only whether a match exists. Evaluation errors propagate.
bool match(const World& world, const Pattern& pattern, const Accepted& accept = {}, const Rejected& reject = {},
           Projection scope = Projection::effects);

// Supply the actor (for an assigned slot), the subject and the arguments in order.
// A requested observation adds the answer from the candidate's successor World.
Ordered collect(const World& world, const Pattern& pattern, const std::string& function,
                const Derivation& after = {});

} // namespace strix::actions
