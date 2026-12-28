// Use live selectors and actual zone order for finite searches. An argument
// with no enumerable source must be supplied before the search can answer.
#include "discovery/operations/domain.hpp"

namespace strix::actions {
namespace {

std::vector<std::optional<InstanceId>> subjects(const World& world, const Pattern& input, const Transfer* route) {
    if (route && route->pick == Transfer::Pick::first) return {input.subject};
    if (input.subject) {
        world.instance(*input.subject);
        return {input.subject};
    }

    const auto& action = input.operation;
    if (!route) {
        const auto ids = world.find(action.name);
        return {ids.begin(), ids.end()};
    }

    const auto* source = world.zones().forActor(action.actor, route->from);
    if (!source) {
        const auto path = action.actor.name + "." + route->from;
        throw runtimeFailure("Unbound", "missing zone " + path, path);
    }
    return {source->members.begin(), source->members.end()};
}

std::vector<Scalar> instances(const World& world, const std::string& selector) {
    const auto ids = world.find(selector);
    return {ids.begin(), ids.end()};
}

std::vector<Scalar> choices(const World& world, const Transfer& route) {
    if (!route.choices) return instances(world, route.choice);

    const auto literals = route.choices(world);
    return {literals.begin(), literals.end()};
}

void arguments(Domain& result, const expression::Function& body, const Pattern& pattern) {
    const auto& supplied = pattern.arguments;
    if (supplied.size() + 1 > body.parameters.size()) {
        throw runtimeFailure("InvalidArity", body.arityError(), body.name);
    }

    for (std::size_t i = 0; i + 1 < body.parameters.size(); ++i) {
        if (i < supplied.size() && supplied[i]) {
            result.arguments.push_back({*supplied[i]});
            continue;
        }

        const auto& parameter = body.parameters[i + 1];
        const auto& node = body.nodes[parameter.slot];
        if (parameter.live && !node.type.empty()) {
            const auto& selector = parameter.membership.empty() ? node.type : parameter.membership;
            result.arguments.push_back(instances(result.world, selector));
        } else if (node.type == "Boolean") {
            result.arguments.push_back({false, true});
        } else {
            const auto path = body.name + "." + node.text;
            throw runtimeFailure("Indeterminate", "supply a value for " + path, path);
        }
    }
}

} // namespace

std::size_t Domain::arity() const {
    const auto participants = operation.slot.empty() ? 1u : 2u;
    return participants + arguments.size();
}

Domain domain(const World& world, const Pattern& pattern) {
    Domain result{world, pattern.operation, {}, {}};
    const auto& rules = world.rules();
    const auto& name = pattern.operation.name;
    rules.symbols.require(name);
    const auto* route = assignedRoute(world, pattern.operation);

    if (rules.performs(name, strata::Effect::update)) {
        arguments(result, rules.clauses.at(name), pattern);
    } else if (route) {
        if (pattern.arguments.size() > (route->choice.empty() ? 0u : 1u)) {
            throw runtimeFailure("InvalidArity", "unexpected input for " + name, name);
        }
        if (!pattern.arguments.empty() && pattern.arguments.front()) {
            result.arguments.push_back({*pattern.arguments.front()});
        } else if (!route->choice.empty()) {
            result.arguments.push_back(choices(world, *route));
        }
    } else {
        throw runtimeFailure("InvalidOperand", name + " does not designate an operation", name);
    }

    result.subjects = subjects(world, pattern, route);
    return result;
}

} // namespace strix::actions
