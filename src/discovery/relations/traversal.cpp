// Enumerate actual links from their owners. Only a selected concept exposes field
// requirements in place of the concrete values supplied by a definition or individual.
#include "discovery/relations/traversal.hpp"
#include "language/universe/universe.hpp"

namespace strix::relations {

// Incomplete definitions do not yet have catalog entries. If the requested
// field is waiting on one, an empty answer would be a false negative.
bool Traversal::offers(const std::string& name, const std::string& key) const {
    const auto& rules = world.rules();
    if (rules.selectsSubjects(name)) return key == "_" || key == rules.role(name).subject;
    if (rules.catalog.instantiable(name)) return key == "_" || rules.catalog.definition(name).find(key);

    const auto* symbol = rules.symbols.find(name);
    if (!symbol || symbol->ready()) return false;

    const auto& item = rules.declaration(name);
    for (const auto& field : item.bindings) {
        if (key == field.key || key == "_") rules.symbols.require(name);
    }
    return false;
}

Keys Traversal::keys(const Scalar& source) const {
    Keys keys;
    const auto& rules = world.rules();
    if (const auto* id = std::get_if<InstanceId>(&source)) {
        const auto& instance = view.lookup(*id);
        const auto* policy = rules.universe->collectionPolicy();
        if (policy && world.zones().containing(*id) && !instance.find(policy->location)) {
            keys.push_back(policy->location);
        }
        for (const auto& [zoneId, zone] : world.zones().all()) {
            if (zone.owner == *id) keys.push_back(zone.name);
        }

        stored(keys, instance.fields);
        const auto derived = rules.derivedFields(instance.definition);
        keys.insert(keys.end(), derived.begin(), derived.end());
        return keys;
    }

    const auto* ref = std::get_if<Reference>(&source);
    if (!ref || ref->layer != Layer::world || view.provided(*ref)) return Reader::keys(source);

    rules.symbols.require(ref->name);
    if (rules.selectsSubjects(ref->name)) return {rules.role(ref->name).subject};
    if (rules.catalog.instantiable(ref->name)) stored(keys, rules.catalog.definition(ref->name).values);
    return keys;
}

void Traversal::step(Points& next, const Scalar& source, const std::string& key, const InstanceId* endpoint) const {
    const auto* ref = std::get_if<Reference>(&source);
    const auto& rules = world.rules();
    if (!ref || ref->selected || ref->layer != Layer::world || view.provided(*ref) ||
        (!rules.hasClause(ref->name) && !rules.peerGroup(ref->name))) {
        return Reader::step(next, source, key, endpoint);
    }

    if (!rules.selectsSubjects(ref->name) || rules.role(ref->name).subject != key) return;

    // A closed membership question need only check the supplied individual.
    if (endpoint) {
        if (world.matches(ref->name, *endpoint)) next.push_back(*endpoint);
        return;
    }

    const auto ids = world.find(ref->name);
    next.insert(next.end(), ids.begin(), ids.end());
}

} // namespace strix::relations
