// An operation's contract determines which input supplies the subject. In
// particular, drawing a card from the front of a zone takes no written target.
#include "runtime/operations/application.hpp"

namespace strix::actions {

static const InstanceId& individual(const Scalar& value, const Source& at) {
    const auto* id = std::get_if<InstanceId>(&value);
    if (!id) at.fail("expected a live participant", "IncompatibleType", Phase::runtime);

    return *id;
}

Pattern pattern(const World& world, const Application& held, const Source& at) {
    const auto& [operation, inputs] = *held.data;
    const auto& name = operation.name;
    const auto& rules = world.rules();
    rules.symbols.require(name);

    const auto* route = assignedRoute(world, operation);
    const bool written = !route || route->pick == Transfer::Pick::chosen;
    const bool authored = rules.performs(name, strata::Effect::update);
    if (!authored && !route) at.fail(name + " does not designate an operation", "InvalidOperand", Phase::runtime);

    const auto arity = authored ? rules.clauses.at(name).parameters.size()
                                : std::size_t(written) + !route->choice.empty();
    if (inputs.size() != arity) {
        const auto expected = std::to_string(arity) + (arity == 1 ? " input" : " inputs");
        at.fail(operation.address() + " expects " + expected + ", use _ to leave a position open",
                "InvalidArity", Phase::runtime);
    }

    Pattern result{operation};
    if (written && inputs.front()) {
        result.subject = individual(*inputs.front(), at);
        world.instance(*result.subject);
    }

    result.arguments.assign(inputs.begin() + written, inputs.end());
    if (!authored && !result.arguments.empty() && result.arguments.front()) {
        const auto& value = *result.arguments.front();
        if (route->choices) {
            if (!std::holds_alternative<Atom>(value)) at.fail("expected an Atom choice", "IncompatibleType", Phase::runtime);
        } else if (!world.matches(route->choice, individual(value, at))) {
            at.fail("expected a " + route->choice, "IncompatibleType", Phase::runtime);
        }
    }
    return result;
}

ActionRequest complete(const World& world, const Application& held, const Source& at) {
    const auto supplied = pattern(world, held, at);
    if (held.data->open()) {
        at.fail("supply every input before using " + supplied.operation.address(), "Indeterminate", Phase::runtime);
    }

    ActionRequest result{supplied.operation, supplied.subject};
    for (const auto& value : supplied.arguments) result.arguments.push_back(*value);
    return result;
}

Application hold(const ActionRequest& input) {
    Positions inputs;
    if (input.subject) inputs.emplace_back(*input.subject);
    inputs.insert(inputs.end(), input.arguments.begin(), input.arguments.end());
    return application(input.operation, std::move(inputs));
}

} // namespace strix::actions
