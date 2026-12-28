// Two seats use one list. A change must address one copy in one world, and
// altering the chosen format must affect validation without changing the list.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "decks/setup.hpp"
#include "language/universe/universe.hpp"

#include <set>

using namespace strix;

static void compare(const Program& program) {
    auto world = practice::start(program, 42);
    const auto repeated = practice::start(program, 42);
    const auto owners = world.find("Player");
    check(owners.size() == 2, "expected two owners");
    check(world.find("Deck").size() == 2, "expected two live decks");

    const auto& book = world.rules().catalog;
    const std::string guard = "Card.Stone_Guard";
    std::set<InstanceId> all;
    for (const auto& owner : owners) {
        const auto* current = world.zones().find(owner, "Deck");
        const auto* replay = repeated.zones().find(owner, "Deck");
        check(current && replay, "missing a player's deck");

        const auto& deck = *current;
        check(world.instance(deck.id).definition == "Deck", "missing deck identity");
        check(all.insert(deck.id).second, "players share one deck");
        check(replay->members == deck.members, "same seed gave different order");
        check(deck.members.size() == 7, "deck size");

        int guards = 0;
        for (const auto& id : deck.members) {
            check(all.insert(id).second, "an instance occurs twice");
            if (world.instance(id).definition == guard) ++guards;
        }
        check(guards == 5, "wrong multiplicity for " + owner.name);
    }

    check(world.find("Card").size() == 14, "lost inherited card membership");
    const auto ids = world.find(guard);
    check(ids.size() == 10, "definition lookup");
    const auto target = ids.front();
    world.apply("Sting", target);

    for (const auto& id : ids) {
        const auto life = get<Number>(world.instance(id).fields, "Health");
        check(life == (id == target ? 4 : 5), "changed wrong copy");
    }

    check(get<Number>(book.definition(guard).values, "Health") == 5, "mutated definition");
    check(get<Number>(repeated.instance(target).fields, "Health") == 5, "mutated another match");
    check(World(program).instances().size() == 2, "list loaded as live cards");
}

static void otherSeat(Document files) {
    const auto extra = parse(R"(:: Strict ^Practice
    MaxCopies : 3
:: Tournament ^Harbor
    Format : @Strict
; Cy ^Player
    Name : "Cy"
    Life : 10
    Attack : @Hit
    DeckList : @Tournament
)");
    files.insert(files.end(), extra.begin(), extra.end());

    const auto program = compile(files);
    rejects([&] { practice::start(program, 42); },
            "Tournament against Strict: invalid count for Card.Stone_Guard");
}

static void missingSeat(Document files) {
    files.push_back(parse("; Cy ^Player\n    DeckList : @Unfinished").front());
    const auto program = compile(files);
    const World design(program);
    check(design.pending().count({"Cy"}) == 1, "lost pending player");
    rejects([&] { practice::start(program, 42); }, "; Cy.DeckList -> @Unfinished [undefined]");
}

static void invalidFormat(Document files, const std::string& name, const std::string& limit,
                          const std::string& reason) {
    for (auto& item : files) {
        if (item.name != "Practice") continue;
        for (auto& binding : item.bindings) {
            if (binding.key == name) binding.value = limit;
        }
    }

    const auto program = compile(files);
    rejects([&] { practice::start(program, 42); }, "Harbor against Practice: " + reason);
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 3, "expected deck sources and Universe");
        const std::string path = argv[1];
        const auto data = readFiles({path + "/match.strix", path + "/catalog.strix", path + "/types.strix"});
        const auto universe = std::make_shared<strata::Universe>(readFiles({argv[2]}));
        compare(compile(data, universe));
        otherSeat(data);
        missingSeat(data);
        invalidFormat(data, "MaxCopies", "3", "invalid count for Card.Stone_Guard");
        invalidFormat(data, "MinCards", "8", "below MinCards");
        invalidFormat(data, "MaxCards", "6", "exceeds MaxCards");
        invalidFormat(data, "MaxPoints", "23", "exceeds MaxPoints");
    });
}
