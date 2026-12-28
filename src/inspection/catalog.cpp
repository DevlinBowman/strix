// Enumerate declarations, supplied names, live subjects and incomplete work
// from their owning structures. Rebuild the view after additions or changes.
#include "inspection/catalog.hpp"
#include "language/universe/universe.hpp"

namespace strix::inspection {

std::string status(const Symbol& entry) {
    if (!entry.defined()) return "Undefined";
    if (entry.supplied && entry.universe != "Strix") return "Strix (" + entry.universe + ")";
    if (!entry.universe.empty()) return "Native (" + entry.universe + ")";

    bool missing = entry.blockedBy || entry.issue;
    for (const auto& use : entry.expected) {
        if (use.evidence == Evidence::incompatible) return "Conflicted";
        if (use.evidence != Evidence::satisfied) missing = true;
    }

    return missing ? "Incomplete" : "Defined";
}

const Declarations& definitions(const Rulebook& rules, Kind kind) {
    if (kind == Kind::supplied) return rules.universe->module().definitions;
    return rules.declarations;
}

const Declaration* declaration(const World& world, const Target& target) {
    if (target.kind == Kind::opening) return world.openingRequest({target.name});
    if (target.kind == Kind::instance || target.kind == Kind::input) return nullptr;

    const auto& rules = world.rules();
    const auto& records = definitions(rules, target.kind);
    const auto& name = target.kind == Kind::symbol ? rules.symbols.origin(target.name) : target.name;
    const auto item = records.find(name);
    return item == records.end() ? nullptr : &item->second;
}

std::vector<std::string> declarationLineage(const Rulebook& rules, const std::string& model) {
    const auto* entry = rules.symbols.find(model);
    if (entry && entry->ready() && rules.catalog.instantiable(model)) return rules.lineage(model);
    return {model};
}

static Links supplied(const Rulebook& rules) {
    Links links;
    for (const auto& [name, contract] : rules.roles()) {
        links.push_back({{Kind::supplied, name}});
    }

    const auto& module = rules.universe->module();
    for (const auto& [name, entry] : module.symbols.all()) {
        if (rules.roles().count(name)) continue;
        links.push_back({{Kind::supplied, name}});
    }

    for (const auto& [name, entry] : rules.symbols.all()) {
        if (entry.universe != "Strix") continue;
        if (module.symbols.find(name)) continue;
        links.push_back({{Kind::symbol, name}});
    }
    return links;
}

Links zoneCommands(const World& world, const Zone& zone, const InstanceId& member, const Transfer* filter) {
    Links result;
    for (const auto& [address, route] : world.transfersFrom(zone.id, member)) {
        if (filter && filter != route) continue;
        if (route->pick == Transfer::Pick::first && !(member == zone.members.front())) continue;

        ZoneCommand operation{address, route->choice};
        const auto* destination = world.zones().shared(route->to);
        if (destination) operation.sharedDestination = destination->id;

        if (route->pick == Transfer::Pick::chosen) operation.input += " " + member.name;
        result.push_back({{Kind::instance, member.name}, operation.label(), {}, 0, operation});
    }
    return result;
}

std::vector<Operation> assignedOperations(const World& world) {
    std::vector<Operation> result;
    for (const auto& [actor, instance] : world.instances()) {
        for (const auto& [slot, field] : instance.fields) {
            const auto* value = std::get_if<Scalar>(&field);
            const auto* rule = value ? std::get_if<Reference>(value) : nullptr;
            if (!rule) continue;

            const auto& name = rule->name;
            if (world.transfer(name) || world.rules().performs(name, strata::Effect::update)) {
                result.push_back({name, actor, slot});
            }
        }
    }
    return result;
}

Links index(const World& world, Section section) {
    const auto& rules = world.rules();
    if (section == Section::universe) return supplied(rules);

    Links links;
    if (section == Section::inputs) return links;
    if (section == Section::collections) {
        for (const auto& [id, zone] : world.zones().all()) {
            links.push_back({{Kind::instance, id.name}});
        }
        return links;
    }

    if (section == Section::issues) {
        for (const auto& [name, entry] : rules.symbols.all()) {
            if (entry.ready() || name.front() == ';') continue;
            if (rules.peerGroup(name) && rules.declaration(name).anonymous()) continue;
            links.push_back({{Kind::symbol, name}});
        }
    }

    if (section == Section::world || section == Section::actions) {
        for (const auto& name : rules.order) {
            if (rules.peerGroup(name) && rules.declaration(name).anonymous()) continue;
            if (section == Section::actions && !world.transfer(name) && !rules.performs(name, strata::Effect::update)) continue;
            links.push_back({{Kind::symbol, name}});
        }
        if (section == Section::actions) return links;
    }

    if (section != Section::issues) {
        for (const auto& [id, object] : world.instances()) {
            if (section == Section::instances) {
                links.push_back({{Kind::instance, id.name}});
            } else if (world.openingRequest(id)) {
                links.push_back({{Kind::opening, id.name}});
            }
        }
    }

    for (const auto& [id, position] : world.pending()) {
        links.push_back({{Kind::opening, id.name}});
    }
    return links;
}

} // namespace strix::inspection
