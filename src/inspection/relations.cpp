// Keep the live relationships on a selected record and its navigable links
// in agreement. Ordinary references remain visible independently of eligibility.
#include "inspection/catalog.hpp"
#include "language/universe/universe.hpp"

#include <set>
#include <utility>

namespace strix::inspection {

Facts connections(const World& world, const InstanceId& id, Direction direction) {
    Facts connected;
    for (const auto& [source, object] : world.instances()) {
        const bool outgoing = direction == Direction::both && source == id;
        for (const auto& row : world.facts({Scalar{source}, "_", {}})) {
            const auto* target = std::get_if<InstanceId>(&row.target);
            if (target && (outgoing || *target == id)) connected.push_back(row);
        }
    }
    return connected;
}

std::string stateBinding(const Rulebook& rules, const std::string& outcome) {
    const auto& owner = rules.symbols.origin(outcome);
    if (!rules.peerGroup(owner) || rules.declaration(owner).anonymous()) return {};

    return owner + " : ^" + outcome;
}

Links liveLinks(const Rulebook& rules, const Relationships& result) {
    Links links;
    for (const auto effect : {strata::Effect::membership, strata::Effect::update}) {
        for (const auto& edge : result.edges) {
            if (edge.effect != effect) continue;

            const auto& rule = edge.source;
            auto token = stateBinding(rules, rule);
            if (effect == strata::Effect::update) token = "@" + rule + " " + edge.target.name;
            else if (token.empty()) token = "^" + rule;

            links.push_back({{Kind::symbol, rule}, token, Check{rule, edge.target}});
        }
    }
    return links;
}

Links applicable(const World& world, const Target& target) {
    const auto& rules = world.rules();
    const auto& name = target.name;
    Links links;

    if (target.kind == Kind::symbol) {
        if (const auto* route = world.transfer(name)) {
            for (const auto& [id, zone] : world.zones().all()) {
                if (zone.name != route->from) continue;
                for (const auto& member : zone.members) {
                    const auto commands = zoneCommands(world, zone, member, route);
                    links.insert(links.end(), commands.begin(), commands.end());
                }
            }
            return links;
        }

        if (!rules.hasClause(name) || !rules.symbols.find(name)->ready()) return links;

        for (const auto& id : world.find(name)) {
            links.push_back({{Kind::instance, id.name}, {}, Check{name, id}});
        }
    } else if (target.kind == Kind::instance) {
        return liveLinks(rules, world.relationships({name}));
    }
    return links;
}

namespace {

struct Relations {
    const World& world;
    const Rulebook& rules;
    std::set<std::pair<Kind, std::string>> seen;
    Links links;

    void add(Target target, std::string token = {}) {
        if (!seen.emplace(target.kind, target.name).second) return;
        links.push_back({std::move(target), std::move(token)});
    }

    void reference(const std::string& name, const std::string& token = {}, bool supplied = false) {
        if (!supplied && rules.peerGroup(name) && rules.declaration(name).anonymous()) {
            for (const auto& state : rules.branches.at(name).outputs) add({Kind::symbol, state}, "^" + state);
            return;
        }

        const auto kind = supplied || rules.roles().count(name) ? Kind::supplied : Kind::symbol;
        add({kind, name}, token);
    }

    void uses(const Symbols& symbols, const std::string& name, bool supplied = false) {
        const auto* entry = symbols.find(name);
        if (!entry) return;

        for (const auto& [other, symbol] : symbols.all()) {
            for (const auto& use : symbol.users) {
                if (use.owner != name) continue;
                if (!symbol.instanceOf.empty()) {
                    const auto id = other.substr(2);
                    const auto kind = world.instances().count({id}) ? Kind::instance : Kind::opening;
                    add({kind, id}, use.token);
                    continue;
                }
                reference(other, use.call ? other : use.token, supplied);
            }
        }

        std::set<std::string> openings;
        for (const auto& use : entry->users) {
            if (use.owner.front() == ';') openings.insert(use.owner);
            else reference(use.owner, {}, supplied);
        }

        for (const auto& use : entry->expected) reference(use.owner, {}, supplied);
        if (openings.empty()) return;

        for (const auto& [id, object] : world.instances()) {
            const auto* request = world.openingRequest(id);
            if (request && openings.count(subject(*request))) add({Kind::instance, id.name});
        }
        for (const auto& [id, index] : world.pending()) {
            if (openings.count(subject(*world.openingRequest(id)))) add({Kind::opening, id.name});
        }
    }

    void symbol(const std::string& name) {
        const auto* entry = rules.symbols.find(name);
        if (!entry) return;

        if (rules.hasClause(name) && entry->ready()) {
            const auto path = rules.selection(name);
            for (auto it = path.filters.rbegin(); it != path.filters.rend(); ++it) {
                reference(*it, "^" + *it);
            }
            for (const auto& choice : path.alternatives) reference(choice, "^" + choice);
            reference(path.model, "^" + path.model);
        } else if (rules.catalog.instantiable(name)) {
            for (const auto& [id, object] : world.instances()) {
                if (rules.catalog.is(object.definition, name)) add({Kind::instance, id.name});
            }
        }
        uses(rules.symbols, name);
    }

    void value(const Scalar& scalar) {
        if (const auto* ref = std::get_if<Reference>(&scalar)) reference(ref->name, "@" + ref->name);
        if (const auto* id = std::get_if<InstanceId>(&scalar)) add({Kind::instance, id->name});
    }

    void instance(const InstanceId& id) {
        const auto& object = world.instance(id);
        const auto& zones = world.zones();
        for (const auto& [zoneId, zone] : zones.all()) {
            if (zone.owner == id) add({Kind::instance, zoneId.name});
            if (zoneId == id) {
                for (const auto& member : zone.members) add({Kind::instance, member.name});
                if (zone.owner) add({Kind::instance, zone.owner->name});
            }
        }
        if (const auto* zone = zones.containing(id)) add({Kind::instance, zone->id.name});

        reference(object.definition, "^" + object.definition);
        if (world.openingRequest(id)) add({Kind::opening, id.name});
        for (const auto& [key, item] : object.fields) {
            if (const auto* scalar = std::get_if<Scalar>(&item)) {
                value(*scalar);
                continue;
            }

            if (const auto* ids = std::get_if<InstanceList>(&item)) {
                for (const auto& id : *ids) value(id);
                continue;
            }

            if (const auto* ordered = std::get_if<Ordered>(&item)) {
                for (const auto& entry : *ordered) value(entry);
                continue;
            }
            const auto* table = std::get_if<Table>(&item);
            if (!table) continue;
            for (const auto& [ref, cell] : *table) {
                reference(ref.name, "@" + ref.name);
                value(cell);
            }
        }
    }
};

} // namespace

Links related(const World& world, const Target& target) {
    const auto& rules = world.rules();
    Relations result{world, rules, {}, applicable(world, target)};
    const auto& name = target.name;
    result.seen.emplace(target.kind, name);
    for (const auto& link : result.links) result.seen.emplace(link.target.kind, link.target.name);

    switch (target.kind) {
    case Kind::input:
        break;
    case Kind::symbol:
        result.symbol(name);
        break;
    case Kind::supplied:
        result.uses(rules.universe->module().symbols, name, true);
        if (rules.roles().count(name)) result.uses(rules.symbols, name);
        break;
    case Kind::instance:
        result.instance({name});
        break;
    case Kind::opening:
        if (world.instances().count({name})) result.add({Kind::instance, name});
        if (const auto* request = world.openingRequest({name})) result.uses(rules.symbols, subject(*request));
        break;
    }
    return std::move(result.links);
}

} // namespace strix::inspection
