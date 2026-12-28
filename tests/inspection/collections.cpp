// Follow subject hints and the practice deck's ordered collections.
// Preserve each live identity and its position across transfers.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "decks/setup.hpp"
#include "language/universe/universe.hpp"
#include "application/project/project.hpp"

using namespace inspection_test;

static void subjectHints(World& world) {
    auto model = browserFor(world);
    const auto offers = [&](const std::string& word) {
        for (const auto& option : model.hints.items) {
            if (option.word == word) return true;
        }
        return false;
    };

    press(model, ":Ada");
    includes(frame(model), "@Ada");
    includes(frame(model), "Hit Ada");
    check(offers("RaiseWard Ada") && !offers("BreakWard Ada"), "wrong opening ward choices");
    check(!offers("Heal Ada") && !offers("Ada.Hit"), "suggested an invalid command");
    press(model, "\t");
    check(model.input == "@Ada", "did not complete the inspection address");

    press(model, "\033::preview ada");
    check(!offers("@Ada") && offers("Damage Ada"), "wrong preview suggestions");
    for (std::size_t i = 0; i < model.hints.items.size(); ++i) {
        if (model.hints.items.at(model.choice).word == "Damage Ada") break;
        model.key(down, 19);
    }
    press(model, "\t");
    check(model.input == ":preview Damage Ada ", "lost preview or argument position");
    includes(frame(model), "points : ^Integer");
    press(model, "2\n");
    check(!world.instance({"Ada"}).changed(), "preview applied");

    press(model, ":Hit Ada\n:Ada");
    check(offers("Heal Ada") && offers("Restore Ada"), "stale targets after Hit");
}

static void collections(World& world) {
    auto model = browserFor(world);
    const auto actions = command(world, {}, ":help actions").text;
    includes(actions, "Ada.Draw");
    includes(actions, "Ada.Play <member>");
    includes(command(world, {}, ":help Ada.Draw").text, "Define Draw");
    includes(command(world, {}, ":help Ada.Attack").text, "Hit <Standing>");

    press(model, "c/Ada.Hand\n");
    includes(frame(model, 80), "c Collections");
    includes(frame(model), "@Ada.Hand [0]");
    excludes(frame(model), "Ada.Play ");
    press(model, ":Ada.P");
    check(model.hints.items.empty(), "offered Play from an empty hand");
    press(model, "\033:Ada.Dr\t");
    check(model.input == "Ada.Draw", "draw asked for a member");
    press(model, "\n:Ada.Draw\n\033");

    const auto& hand = *world.zones().find({"Ada"}, "Hand");
    const auto first = hand.members.at(0);
    const auto second = hand.members.at(1);
    const auto play = "Ada.Play " + first.name;
    press(model, ":Ada.Play ");
    check(model.hints.items.size() == 2, "included a card outside Ada's hand");
    check(model.hints.items[0].word == first.name && model.hints.items[1].word == second.name,
          "did not follow hand order");
    includes(frame(model), world.instance(first).definition);
    press(model, "\033");
    const auto content = frame(model);
    includes(content, "@Ada.Hand [2]");
    includes(content, instanceHead(first, world.instance(first).definition));
    includes(content, play);
    includes(content, "Ada.Discard " + second.name);
    excludes(content, "Bea.Play");
    excludes(content, "Ada.Retire");
    check(command(world, {}, "@Ada.Hand").text == command(world, {}, "; Ada Hand").text,
          "addresses disagree");

    press(model, "\n");
    check(model.current()->target.name == first.name, "lost first card");
    includes(frame(model), "Name :");
    includes(frame(model), play);
    press(model, "j");
    check(model.current()->target.name == second.name, "lost second card");
    press(model, "h");
    check(model.current()->target.name == hand.id.name, "lost collection on return");

    press(model, "@Ada.Hand\n::preview " + play + "\n");
    check(hand.members.size() == 2, "preview changed hand");
    press(model, ":" + play + "\n\033");
    includes(frame(model), "@Ada.Hand [1]");
    excludes(frame(model), play);
    check(hand.members.front() == second, "lost surviving card");
    press(model, "t");
    includes(frame(model), "Hand -> Board");
    press(model, "jj");
    includes(frame(model), "@Ada.Hand [2]");
    includes(frame(model), play);

    press(model, "i/; Ada\n\n/Hand\n");
    check(model.current()->target.name == hand.id.name, "cannot reach owner's hand");
    press(model, "c/Board\n");
    includes(frame(model), "@Board [1]");
    excludes(frame(model), "Ada.Board");
    excludes(frame(model), "Bea.Board");
    press(model, ":Bea.Ret");
    check(model.hints.items.empty(), "suggested retiring another player's card");
    press(model, "\033:Ada.Retire ");
    check(model.hints.items.size() == 1 && model.hints.items.front().word == first.name, "missing shared choice");
    press(model, "\033\n");
    check(model.current()->target.name == first.name, "lost moved card");
    includes(frame(model), "Ada.Retire " + first.name);
    excludes(frame(model), play);
    press(model, "c/Ada.Deck\n\nj");
    excludes(model.detail().text, "Ada.Draw");
    press(model, "k");
    includes(model.detail().text, "Ada.Draw");

    press(model, ":Ada.Play " + first.name + "\nt");
    includes(model.detail().text, "Ada.Play : @Play");
    includes(model.detail().text, "is not in Ada.Hand");
    press(model, ":Ada.Attack Bea\n\033");
    includes(model.detail().text, "Ada.Attack : @Hit");
    includes(model.detail().text, "Hit Bea : true");
    includes(model.detail().text, "Life : 10 -> 5");

    press(model, "i/; " + second.name + "\nh");
    check(model.current()->target.name == second.name, "failed to reveal card in hand");
    check(model.rows[model.cursor.index - 1].target.name == hand.id.name, "misplaced hand card");
    press(model, ":Ada.Play " + second.name + "\n\033");
    check(model.current()->target.name == second.name, "lost selected card after playing it");
    model.key(left, 19);
    check(model.current()->target.name == world.zones().shared("Board")->id.name, "card did not move to Board");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing root");
        const std::string root = argv[1];
        const auto path = root + "/tests/fixtures/decks/";
        const auto game = readFiles({path + "match.strix", path + "catalog.strix", path + "types.strix"});
        const auto universe = readFiles({root + "/universes/strata.strix"});
        const auto rules = std::make_shared<strata::Universe>(universe);

        const auto fixture = readProject(root + "/tests/fixtures/duel");
        World players(compile(readFiles(fixture.world), rules));
        subjectHints(players);

        auto world = practice::start(compile(game, rules), 42);
        collections(world);
    });
}
