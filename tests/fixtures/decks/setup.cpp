// Interpret the example's format fields as game policy. Validate every list
// before dealing so no player can receive a partial starting deck.
#include "setup.hpp"
#include "card_zones/zones.hpp"

#include <algorithm>
#include <random>
#include <utility>

namespace practice {

using namespace strix;

static const Table& checkedList(const Catalog& catalog, const Reference& list) {
    const auto& data = catalog.boundValues(list.name);
    const auto& format = get<Reference>(data, "Format");
    const auto& limits = catalog.boundValues(format.name);

    const auto minimum = get<Number>(limits, "MinCards");
    const auto maximum = get<Number>(limits, "MaxCards");
    const auto copies = get<Number>(limits, "MaxCopies");
    const auto budget = get<Number>(limits, "MaxPoints");
    if (minimum < 0 || maximum < minimum || copies < 1 || budget < 0) {
        throw std::runtime_error("invalid limits in " + format.name);
    }

    const auto& content = get<Table>(data, "Content");
    const auto reason = list.name + " against " + format.name + ": ";
    std::int64_t total = 0;
    std::int64_t points = 0;

    for (const auto& [card, value] : content) {
        const auto* amount = std::get_if<Number>(&value);
        if (!amount) throw std::runtime_error(reason + "expected an integer count for " + card.name);

        const auto count = *amount;
        if (count < 1 || count > copies) throw std::runtime_error(reason + "invalid count for " + card.name);

        total += count;
        if (total > maximum) throw std::runtime_error(reason + "exceeds MaxCards");

        const auto cost = get<Number>(catalog.definition(card.name).values, "Points");
        if (cost < 0) throw std::runtime_error("negative Points on " + card.name);

        points += static_cast<std::int64_t>(count) * cost;
        if (points > budget) throw std::runtime_error(reason + "exceeds MaxPoints");
    }

    if (total < minimum) throw std::runtime_error(reason + "below MinCards");
    return content;
}

World start(const Program& program, std::uint32_t seed) {
    // The deal needs the entire opening roster. A deferred seat must not vanish.
    for (const auto& request : program.opening) program.rules->symbols.require(subject(request));

    World world(program);
    const auto owners = world.find("Player");
    std::map<InstanceId, const Table*> lists;
    for (const auto& id : owners) {
        const auto& player = world.instance(id);
        const auto& list = get<Reference>(player.fields, "DeckList");
        lists.emplace(id, &checkedList(world.rules().catalog, list));
    }

    std::mt19937 random(seed);
    for (const auto& [owner, list] : lists) {
        const auto deck = world.create("Deck");
        std::vector<InstanceId> cards;
        for (const auto& [card, value] : *list) {
            const auto& source = world.rules().catalog.definition(card.name).at;
            const Declaration copy{source, true, "_", card.name, {{source, "Owner", owner.name, {}}}};
            const auto count = std::get<Number>(value);
            for (Number i = 0; i < count; ++i) {
                cards.push_back(world.instantiate(copy));
            }
        }

        std::shuffle(cards.begin(), cards.end(), random);
        world.openZone(owner, deck, std::move(cards));
    }

    card_zones::prepareZones(world, owners);
    return world;
}

} // namespace practice
