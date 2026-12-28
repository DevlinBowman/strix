// Let a Strix function choose what to retain from each successful request.
// Its result is one ordinary ordered item, even when it is itself a collection.
#include "discovery/operations/domain.hpp"
#include "language/sequences/combine.hpp"

namespace strix::actions {

static std::vector<Value> participants(const ActionRequest& input, const Invocation& preview) {
    std::vector<Value> values;
    if (!input.operation.slot.empty()) values.emplace_back(input.operation.actor);
    if (input.subject) values.emplace_back(*input.subject);
    else values.emplace_back(std::get<Movement>(preview.result.effect).member);

    values.insert(values.end(), input.arguments.begin(), input.arguments.end());
    return values;
}

Ordered collect(const World& world, const Pattern& pattern, const std::string& function,
                const Derivation& after) {
    const auto& rules = world.rules();
    rules.symbols.require(function);
    const auto found = rules.functions.find(function);
    if (found == rules.functions.end()) {
        throw runtimeFailure("InvalidOperand", "expected a function at " + function, function);
    }

    const auto options = domain(world, pattern);
    const auto& body = found->second;
    if (body.parameters.size() != options.arity() + (after ? 1 : 0)) {
        body.at.fail(body.arityError(), "InvalidArity", Phase::runtime);
    }

    Ordered results;
    sequence::Extent size;
    const auto collectOne = [&](const ActionRequest& input, const Invocation& preview) {
        auto values = participants(input, preview);
        if (after) values.push_back(after(*preview.projected));

        const auto value = world.callValue(function, values);
        auto item = sequence::pack(value, body.at);
        size.include(item, body.at);
        results.push_back(std::move(item));
        return Visit::next;
    };
    options.visit(collectOne, {}, after ? Projection::world : Projection::effects);
    return results;
}

} // namespace strix::actions
