// Validate both endpoints before proposing an ordered transfer. Committing
// swaps in the two prepared lists together, preserving the member's identity.
#include "runtime/zones/collections.hpp"

#include <algorithm>
#include <set>

namespace strix {

const Zone* Zones::find(const InstanceId& owner, const std::string& name) const {
    for (const auto& [id, zone] : collections) {
        if (zone.owner == owner && zone.name == name) return &zone;
    }
    return nullptr;
}

const Zone* Zones::shared(const std::string& name) const {
    for (const auto& [id, zone] : collections) {
        if (!zone.owner && zone.name == name) return &zone;
    }
    return nullptr;
}

const Zone* Zones::forActor(const InstanceId& actor, const std::string& name) const {
    if (const auto* zone = shared(name)) return zone;
    return find(actor, name);
}

const Zone* Zones::containing(const InstanceId& member) const {
    for (const auto& [id, zone] : collections) {
        const auto& list = zone.members;
        if (std::find(list.begin(), list.end(), member) != list.end()) return &zone;
    }
    return nullptr;
}

const Zone& Zones::require(const InstanceId& owner, const std::string& name) const {
    const auto* zone = forActor(owner, name);
    if (!zone) throw runtimeFailure("Unbound", "missing zone " + owner.name + "." + name, owner.name + "." + name);

    return *zone;
}

void Zones::open(Zone zone) {
    if (collections.count(zone.id)) throw runtimeFailure("Contradiction", "duplicate zone " + zone.id.name, zone.id.name);

    for (const auto& [id, current] : collections) {
        if (current.name != zone.name) continue;
        if (current.owner && zone.owner && !(current.owner == zone.owner)) continue;
        throw runtimeFailure("Contradiction", "duplicate zone " + zone.address(), zone.address());
    }

    std::set<InstanceId> seen;
    for (const auto& member : zone.members) {
        if (containing(member) || !seen.insert(member).second) {
            throw runtimeFailure("Contradiction", member.name + " already has a zone", member.name);
        }
    }

    collections.emplace(zone.id, std::move(zone));
}

Movement Zones::propose(const InstanceId& owner, const Transfer& route,
                        const std::optional<InstanceId>& choice) const {
    const auto& from = require(owner, route.from);
    const auto& to = require(route.recipient.value_or(owner), route.to);
    if (&from == &to && !route.effect) throw runtimeFailure("InvalidOperand", "expected different zones");

    const auto source = from.address();
    if (route.pick == Transfer::Pick::first && choice) {
        throw runtimeFailure("InvalidOperand", "takes the first member of " + source, source);
    }
    if (route.pick == Transfer::Pick::chosen && !choice) {
        throw runtimeFailure("InvalidOperand", "choose a member of " + source, source);
    }
    if (from.members.empty()) throw runtimeFailure("UnsatisfiedRequirement", source + " is empty", source);

    const auto member = choice.value_or(from.members.front());
    Movement result{member, from, to};
    auto& list = result.source.members;
    const auto found = std::find(list.begin(), list.end(), member);
    if (found == list.end()) throw runtimeFailure("UnsatisfiedRequirement", member.name + " is not in " + source, source);

    // An operation within one zone stages field writes only. A position
    // change must preserve membership and the existing order of the list.
    if (result.withinZone()) return result;

    list.erase(found);
    result.destination.members.push_back(member);

    return result;
}

void Zones::commit(const Movement& movement) {
    if (movement.withinZone()) return;

    auto& from = collections.at(movement.source.id);
    auto& to = collections.at(movement.destination.id);
    auto remaining = movement.source.members;
    auto received = movement.destination.members;

    from.members.swap(remaining);
    to.members.swap(received);
}

} // namespace strix
