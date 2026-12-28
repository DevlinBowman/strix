// Supply live answers to expressions and retain the exact supporting records
// when a host asks to explain a call. Ordinary calls need no snapshots.
#include "runtime/world.hpp"
#include "runtime/selection/selection.hpp"
#include "language/universe/universe.hpp"

namespace strix {

Evaluation World::contextFor(Eligibility* record) const {
    const auto& world = *this;
    const auto& rules = world.rules();
    const auto lookup = [&world, record](const InstanceId& id) -> const Instance& {
        const auto& current = world.instance(id);
        if (!record) return current;

        return record->observed.try_emplace(id, current).first->second;
    };
    Evaluation context{rules.functions, rules.catalog, rules.symbols, lookup};
    context.world = [&world]() -> const WorldView& { return world; };
    context.provider = [&rules] { return rules.universe->evaluation(); };
    context.observed = readLog.get();
    const auto* collections = rules.universe->collectionPolicy();
    context.relationship = [&world, collections](const InstanceId& id, const std::string& key) -> std::optional<InstanceId> {
        const auto& zones = world.zones();
        const bool membership = collections && key == collections->location;
        const auto* zone = membership ? zones.containing(id) : zones.find(id, key);
        if (zone) return zone->id;
        return {};
    };
    context.singleton = [&world](const std::string& name) -> std::optional<InstanceId> {
        if (const auto* zone = world.zones().shared(name)) return zone->id;
        return {};
    };
    return context;
}

Evaluation World::evaluation(std::vector<Eligibility>* decisions) const {
    auto context = contextFor();
    context.memberOf = [this, decisions](const std::string& name, const InstanceId& id) {
        if (!decisions) return matches(name, id);

        decisions->push_back(eligibility(name, id));
        return decisions->back().accepted();
    };
    context.derive = [this, decisions](const std::string& property, const InstanceId& id) {
        Eligibility* record = nullptr;
        if (decisions) record = &decisions->emplace_back(Eligibility{id, book});

        const auto view = contextFor(record);
        strata::SelectionRun run{*book, id, view};
        return run.state(property, record ? &record->steps : nullptr);
    };
    return context;
}

Value World::callValue(const std::string& name, const std::vector<Value>& arguments) const {
    return evaluation().callValue(name, arguments);
}

Scalar World::call(const std::string& name, const std::vector<Scalar>& arguments) const {
    return evaluation().call(name, arguments);
}

Observation World::observe(const std::string& name, const std::vector<Scalar>& arguments) const {
    Observation result;
    result.value = evaluation(&result.decisions).call(name, arguments, {}, &result.reads);
    return result;
}

CallTrace World::trace(const std::string& name, std::vector<Scalar> arguments) const {
    auto result = observe(name, arguments);
    return {name, std::move(arguments), std::move(result)};
}

Eligibility World::eligibility(const std::string& name, const InstanceId& subject) const {
    Eligibility result{subject, book};
    const auto context = contextFor(&result);
    const auto path = book->selection(name);
    result.rejectedBy = book->rejectedBy(path, subject, context, &result.steps);
    return result;
}

bool World::matches(const std::string& name, const InstanceId& subject) const {
    return book->rejectedBy(book->selection(name), subject, contextFor()).empty();
}

std::string World::state(const std::string& property, const InstanceId& subject) const {
    const auto context = contextFor();
    const auto result = strata::SelectionRun{*book, subject, context}.state(property);
    return result ? result->name : std::string{};
}

} // namespace strix
