// Exercise the player-facing commands against an actual deal. Check that
// ownership, hand order and live identity agree with every preview and move.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "application/session/commands.hpp"
#include "decks/setup.hpp"
#include "language/universe/universe.hpp"

#include <set>

using namespace strix;

const InstanceId ada{"Ada"};
const InstanceId bea{"Bea"};

static const std::vector<InstanceId>& members(const World& world, const InstanceId& owner,
                                               const std::string& name) {
    const auto* zone = world.zones().find(owner, name);
    check(zone, "missing " + owner.name + "." + name);
    return zone->members;
}

static void actors(World world) {
    const auto life = [&](const InstanceId& id) {
        return get<Number>(world.instance(id).fields, "Life");
    };

    check(command(world, {}, "@Ada.Attack").text.find("@Hit") != std::string::npos, "lost assignment");
    const auto forecast = world.perform(ada, "Attack", bea, Execution::preview);
    check(forecast.actor == ada && forecast.operation.name == "Hit", "wrong performer");
    check(std::get<Preview>(forecast.effect).change.single().after == Scalar{5} && life(bea) == 10, "bad forecast");

    const auto hit = world.perform(ada, "Attack", bea, Execution::apply);
    check(std::get<Change>(hit.effect).admission.subject == bea, "confused actor and target");
    check(life(bea) == 5 && life(ada) == 10, "hit changed the actor");

    command(world, {}, "Bea.Attack @Ada");
    check(life(ada) == 8, "ignored Bea's assigned action");
    rejects([&] { command(world, {}, "Ada.Jab Bea"); }, "no assigned operation at Ada.Jab");
    rejects([&] { command(world, {}, "Ada.Attack"); }, "Ada.Attack needs a target");
    rejects([&] { command(world, {}, "Ada.DeckList Bea"); },
            "Ada.DeckList does not designate an operation");

    command(world, {}, "Ada.Attack Bea");
    rejects([&] { command(world, {}, "Ada.Attack Bea"); }, "Bea not Standing");
    check(life(bea) == 0, "bypassed target admission");
}

static void turns(World world) {
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    const auto deck = members(world, ada, "Deck");
    const auto other = members(world, bea, "Deck");
    const auto card = deck.front();
    const auto model = world.instance(card).definition;
    const auto size = world.instances().size();

    const auto preview = run(":preview Ada.Draw");
    check(preview.find(card.name + " ^" + model + " : Deck -> Hand") != std::string::npos, "wrong top card");
    check(members(world, ada, "Deck") == deck && members(world, ada, "Hand").empty(),
          "preview moved a card");
    rejects([&] { run("Ada.Draw " + card.name); }, "takes the first member of Ada.Deck");
    rejects([&] { run("Ada.Play"); }, "choose a member of Ada.Hand");

    check(run("Ada.Draw") == preview, "draw disagreed with preview");
    run("Ada.Draw");
    run("Bea.Draw");
    check(members(world, ada, "Hand") == std::vector<InstanceId>{card, deck[1]}, "wrong draw order");
    check(run("@Ada.Hand") == run("; Ada Hand"), "different hand views");
    const auto before = run("@Ada.Hand");
    const auto hand = world.resolve("Ada.Hand");
    check(hand.value && std::get<Scalar>(*hand.value) == Scalar{world.zones().find(ada, "Hand")->id},
          "hand address lost its live ID");
    rejects([&] { run("Ada.Play " + other.front().name); },
            other.front().name + " is not in Ada.Hand");
    check(run("@Ada.Hand") == before, "failed play wrote a zone");

    const auto shown = run(":preview Ada.Play @" + card.name);
    check(run("@Ada.Hand") == before, "preview removed a card");
    check(run("Ada.Play " + card.name) == shown, "play disagreed with preview");
    const auto* zone = world.zones().containing(card);
    check(zone && !zone->owner && zone == world.zones().shared("Board"), "lost shared location");
    check(run(":relations " + card.name).find("in @Board [1]") != std::string::npos, "stale card view");
    check(members(world, ada, "Hand") == std::vector<InstanceId>{deck[1]}, "removed the wrong copy");
    check(world.instance(card).definition == model, "replaced the live card");

    rejects([&] { run("Ada.Play " + card.name); }, card.name + " is not in Ada.Hand");
    run("Ada.Discard " + deck[1].name);
    run("Ada.Retire " + card.name);
    check(members(world, ada, "Grave") == std::vector<InstanceId>{deck[1], card}, "lost grave order");
    check(zone->members.empty(), "kept retired card in play");
    check(members(world, bea, "Hand") == std::vector<InstanceId>{other.front()}, "changed another hand");

    for (std::size_t i = 2; i < deck.size(); ++i) run("Ada.Draw");
    rejects([&] { run("Ada.Draw"); }, "Ada.Deck is empty");
    check(world.instances().size() == size, "a transfer created or destroyed a card");

    std::set<InstanceId> seen;
    for (const auto& [id, collection] : world.zones().all()) {
        for (const auto& member : collection.members) {
            check(seen.insert(member).second, "card is in two zones");
        }
    }
    check(seen.size() == deck.size() + other.size(), "lost a card");
}

static void sharedBoard(World world) {
    const auto* board = world.zones().shared("Board");
    check(board && !board->owner, "expected an ownerless Board");
    check(world.find("SharedZone") == std::vector<InstanceId>{board->id}, "wrong shared population");
    check(world.find("OwnedZone").size() == 6, "wrong private population");
    check(world.find("Zone").size() == 7, "instantiated a zone category");
    check(!world.zones().find(ada, "Board") && !world.zones().find(bea, "Board"), "private Board");
    rejects([&] { world.create("Board"); }, "<create>: duplicate shared zone Board");

    const auto left = members(world, ada, "Deck").front();
    const auto right = members(world, bea, "Deck").front();
    for (const auto& actor : {ada, bea}) {
        world.perform(actor, "Draw", {}, Execution::apply);
        const auto card = members(world, actor, "Hand").front();
        world.perform(actor, "Play", card, Execution::apply);
    }

    check(board->members == std::vector<InstanceId>{left, right}, "split play across boards");
    check(subjectId(world, "@Board") == board->id, "shared address lost its live ID");
    const auto view = command(world, {}, "@Board").text;
    check(view.find("@Board [2]") != std::string::npos, "wrong shared address");
    check(view.find("Ada.Retire " + left.name) != std::string::npos, "lost Ada's command");
    check(view.find("Bea.Retire " + right.name) != std::string::npos, "lost Bea's command");
    check(view.find("Ada.Retire " + right.name) == std::string::npos, "offered another player's card");

    for (auto mode : {Execution::preview, Execution::apply}) {
        rejects([&] { world.perform(ada, "Retire", right, mode); }, "Ada.Retire cannot move " + right.name);
    }
    world.perform(bea, "Retire", right, Execution::preview);
    check(board->members.size() == 2 && members(world, bea, "Grave").empty(), "preview changed zones");

    world.perform(bea, "Retire", right, Execution::apply);
    check(board->members == std::vector<InstanceId>{left}, "removed another card");
    check(members(world, bea, "Grave") == std::vector<InstanceId>{right}, "wrong Grave");
}

static void authored(Document source, const UniverseSource& universe) {
    const auto extra = parse(R"(:: Reserve ^OwnedZone
:: Center ^SharedZone
:: SetAside ^Transfer
    From : @Hand
    To : @Reserve
    Pick : Chosen
)");
    source.insert(source.end(), extra.begin(), extra.end());
    for (auto& item : source) {
        if (item.name == "Player") item.bindings.push_back({item.at, "Save", "@SetAside", {}});
    }

    auto world = practice::start(compile(source, universe), 9);
    check(world.zones().shared("Center") && world.find("Center").size() == 1, "hard-coded shared type");
    command(world, {}, "Ada.Draw");
    const auto member = members(world, ada, "Hand").front();
    command(world, {}, "Ada.Save " + member.name);
    check(members(world, ada, "Reserve") == std::vector<InstanceId>{member}, "hard-coded a route");
    check(members(world, bea, "Reserve").empty(), "shared a reserve");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        const std::string root = argv[1];
        const auto path = root + "/tests/fixtures/decks/";
        const auto data = readFiles({path + "match.strix", path + "catalog.strix", path + "types.strix"});
        const auto universe = std::make_shared<strata::Universe>(readFiles({root + "/universes/strata.strix"}));
        const auto world = practice::start(compile(data, universe), 42);
        actors(world);
        turns(world);
        sharedBoard(world);
        authored(data, universe);
    });
}
