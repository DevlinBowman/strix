// Interpret zone ancestry once per match. Shared types have one live collection,
// while owned collections are resolved against the player performing a transfer.
#include "zones.hpp"
#include "language/universe/universe.hpp"

#include <set>

namespace card_zones {

using namespace strix;

bool ownsCard(const World& world, const InstanceId& actor, const InstanceId& card) {
    const auto& fields = world.instance(card).fields;
    const auto& owner = std::get<Scalar>(fields.at("Owner"));
    if (std::holds_alternative<InstanceId>(owner)) {
        return std::get<bool>(world.call("Owns", {actor, card}));
    }

    return get<Atom>(fields, "Owner").text == actor.name;
}

static Transfer route(const Catalog& catalog, const std::string& name, const std::set<std::string>& zones) {
    const auto& values = catalog.boundValues(name);
    const auto& from = get<Reference>(values, "From").name;
    const auto& to = get<Reference>(values, "To").name;
    if (!zones.count(from) || !zones.count(to)) throw std::runtime_error(name + " needs two concrete zones");

    const auto& pick = get<Atom>(values, "Pick").text;
    if (pick == "First") return {from, to, Transfer::Pick::first};
    if (pick != "Chosen" && pick != "Own") throw std::runtime_error(name + ".Pick expects First, Chosen or Own");

    Transfer result{from, to, Transfer::Pick::chosen};
    if (pick == "Own") result.allows = ownsCard;
    if (values.count("Eligible")) result.eligible = get<Reference>(values, "Eligible").name;
    return result;
}

void prepareZones(World& world, const std::vector<InstanceId>& owners) {
    const auto& catalog = world.rules().catalog;
    const auto* policy = world.rules().universe->collectionPolicy();
    if (!policy) throw std::runtime_error("the card adapter needs a collection policy");

    // Intermediate types describe a family of zones. Only concrete leaves
    // need automatic instances, and an explicit opening always takes priority.
    std::set<std::string> parents;
    for (const auto& [name, definition] : catalog.definitions()) {
        if (catalog.is(name, policy->base)) parents.insert(definition.parent);
    }

    std::set<std::string> zones;
    for (const auto& [name, definition] : catalog.definitions()) {
        if (name == policy->base || name == policy->shared || name == policy->owned) continue;
        if (!catalog.is(name, policy->base)) continue;
        if (!catalog.is(name, policy->shared) && !catalog.is(name, policy->owned)) continue;
        if (parents.count(name) && !world.zones().shared(name)) continue;

        zones.insert(name);
        if (catalog.is(name, policy->shared)) {
            if (!world.zones().shared(name)) world.openZone(std::nullopt, world.create(name));
            continue;
        }

        for (const auto& owner : owners) {
            if (world.zones().find(owner, name)) continue;
            world.openZone(owner, world.create(name));
        }
    }

    for (const auto& [name, definition] : catalog.definitions()) {
        if (!catalog.is(name, "Transfer") || !definition.find("From")) continue;
        world.bindTransfer(name, route(catalog, name, zones));
    }
}

} // namespace card_zones
