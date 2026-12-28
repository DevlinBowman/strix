// Realize the opening and reserve identities for requests whose types are still incomplete.
#include "runtime/world.hpp"
#include "language/universe/universe.hpp"

#include <utility>

namespace strix {

World::World(const Program& program, std::uint32_t seed)
    : draws(seed), opening(program.opening), book(program.rules) {
    if (!book) throw std::invalid_argument("missing rulebook");
    open(0);
    validate(evaluation());
    bindOpening(program.subjects);
}

const Declaration* World::openingRequest(const InstanceId& id) const {
    const auto live = opened.find(id);
    if (live != opened.end() && live->second.authored) return &opening.at(live->second.index);

    const auto waiting = deferred.find(id);
    if (waiting != deferred.end()) return &opening.at(waiting->second);
    return nullptr;
}

// An explicit shared zone can select its initial members by type. Resolve
// the selection once, after all opening requests have their live identities.
void World::openSharedZones() {
    const auto& catalog = rules().catalog;
    const auto* policy = rules().universe->collectionPolicy();
    if (!policy || !policy->supports(catalog, policy->shared)) return;

    for (const auto& [id, object] : instances()) {
        if (!openingRequest(id) || zones().all().count(id)) continue;
        if (!catalog.is(object.definition, policy->shared)) continue;

        std::vector<InstanceId> members;
        if (object.find(policy->opening)) {
            const auto& type = get<Reference>(object.fields, policy->opening);
            members = find(type.name);
        }
        attachZone(std::nullopt, id, std::move(members));
    }
}

void World::open(std::size_t first) {
    for (auto it = deferred.begin(); it != deferred.end();) {
        auto request = opening.at(it->second);
        if (!book->symbols.problem(subject(request)).empty()) {
            ++it;
            continue;
        }

        request.name = it->first.name;
        const auto index = it->second;
        it = deferred.erase(it);
        opened.emplace(realize(request), Origin{index, true});
    }

    // Named requests always reserve their IDs before anonymous allocation.
    for (const bool anonymous : {false, true}) {
        for (auto index = first; index < opening.size(); ++index) {
            const auto& request = opening[index];
            if ((request.name == "_") != anonymous) continue;

            if (book->symbols.problem(subject(request)).empty()) {
                opened.emplace(realize(request), Origin{index, true});
            } else {
                deferred.emplace(allocate(request), index);
            }
        }
    }

    openSharedZones();
}

} // namespace strix
