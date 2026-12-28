// Filter live IDs using the same typed expressions and membership tests as
// named predicates. Capturing a population freezes membership, never its cards.
#include "runtime/world.hpp"
#include "runtime/selection/selection.hpp"

#include <algorithm>

namespace strix {

// A sequence becomes a population only if all its entries are live IDs.
// Preserve the original sequence for other consumers when it is mixed.
std::optional<InstanceList> Population::individuals(Value& answer) {
    if (auto* list = std::get_if<InstanceList>(&answer)) return std::move(*list);

    const auto* items = std::get_if<Ordered>(&answer);
    if (!items) return {};

    InstanceList ids;
    for (const auto& item : *items) {
        const auto* id = std::get_if<InstanceId>(&item);
        if (!id) return {};
        ids.push_back(*id);
    }
    return ids;
}

InstanceList World::members(const Population& group) const {
    InstanceList ids;
    if (group.captured) ids = *group.captured;
    else if (group.source) {
        auto matches = group.source(*this);
        auto list = Population::individuals(matches);
        if (!list) throw runtimeFailure("InvalidOperand", "expected a population of live individuals");
        ids = std::move(*list);
    } else if (group.zone) {
        ids = locations.all().at(*group.zone).members;
    } else if (group.selector == "_") {
        ids.reserve(objects.size());
        for (const auto& [id, object] : objects) ids.push_back(id);
    } else {
        ids = find(group.selector);
    }

    if (group.predicates.empty()) return ids;

    std::vector<std::vector<Deferred>> inputs;
    for (const auto& test : group.predicates) inputs.push_back(defer(test));

    const auto context = evaluation();
    const auto excluded = [&](const InstanceId& id) {
        strata::SelectionRun run{*book, id, context};
        try {
            for (std::size_t i = 0; i < group.predicates.size(); ++i) {
                if (!run.test(group.predicates[i].body, inputs[i])) return true;
            }
        } catch (const UnmetMembership&) {
            return true;
        }
        return false;
    };

    ids.erase(std::remove_if(ids.begin(), ids.end(), excluded), ids.end());
    return ids;
}

InstanceId World::select(const Lowest& query) const {
    std::optional<Number> minimum;
    InstanceId choice;
    const auto context = evaluation();
    for (const auto& id : members(query.population)) {
        const auto value = context.member(id, query.field);
        const auto* scalar = value ? std::get_if<Scalar>(&*value) : nullptr;
        const auto* score = scalar ? std::get_if<Number>(scalar) : nullptr;
        if (!score) throw runtimeFailure("IncompatibleType", "expected an integer at @" + id.name + "." + query.field, id.name + "." + query.field);

        if (minimum && *score >= *minimum) continue;
        minimum = *score;
        choice = id;
    }
    if (!minimum) throw MissingSubject("no matches for ^" + query.population.selector);
    return choice;
}

// A question with no candidate reads and no membership tests is a single
// proposition. Evaluate it even in a World containing no individuals.
static bool closed(const InlineExpression& test) {
    const auto& body = test.body;
    if (body.parameters.size() != test.inputs.size() + 1) return false;
    const auto slot = body.parameters.front().slot;
    if (body.result == slot) return false;

    for (const auto& node : body.nodes) {
        if (std::find(node.inputs.begin(), node.inputs.end(), slot) != node.inputs.end()) return false;
    }
    return true;
}

Subject World::populationRequest(Population group, const Request& input) {
    // Zones, open relationships and the whole World may contain unrelated types.
    const bool mixed = group.zone || group.selector == "_";
    const auto model = mixed ? std::string{} : book->selection(group.selector).model;
    for (const auto& filter : input.predicates) {
        auto symbols = book->symbols;
        auto test = predicate(symbols, group.selector, model, filter);
        if (filter.key == "?" && closed(test)) {
            if (input.predicates.size() > 1 || (!input.projection.empty() && input.projection != "value")) {
                filter.at.fail("expected a population of live individuals", "InvalidOperand", Phase::runtime);
            }

            test.body.parameters.erase(test.body.parameters.begin());
            Derivation read = [test = std::move(test)](const World& state) {
                return state.evaluation().evaluate(test.body, {}, nullptr, state.defer(test));
            };
            if (input.capture || input.projection == "value") return {read(*this)};
            return {std::move(read)};
        }

        group.predicates.push_back(std::move(test));
    }

    const auto& result = input.projection;
    if (result.empty() || result == "value") {
        if (input.capture || result == "value") {
            group.captured = members(group);
            group.predicates.clear();
            group.source = {};
        }
        return {std::move(group)};
    }

    if (result == "lowest") {
        Lowest query{std::move(group), input.argument};
        if (input.capture) return {Value{Scalar{select(query)}}};
        return {std::move(query)};
    }

    if (result == "exists") return {Value{Scalar{true}}};

    // A random draw is a single choice. Re-reading a binding or previewing
    // an action can never roll a different target.
    if (result == "random") {
        const auto ids = members(group);
        if (ids.empty()) throw MissingSubject("no matches for ^" + group.selector);

        std::uniform_int_distribution<std::size_t> pick(0, ids.size() - 1);
        return {Value{Scalar{ids[pick(draws)]}}};
    }

    throw runtimeFailure("InvalidOperand", "cannot request ?" + result + " on a population");
}

} // namespace strix
