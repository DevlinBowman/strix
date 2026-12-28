// Keep guarantees discovered from declarations in step with live membership,
// including calls through helpers, projected changes and the two inspection views.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"
#include "language/universe/universe.hpp"

using namespace strix;
using Names = std::vector<std::string>;

static void discovery() {
    World world(compile(parse(R"(:: ReadLife -> _
    ; player : ^Vulnerable
    -> RemainingLife player
:: RemainingLife -> _
    ; subject : ^Alive
    -> subject.Life
:: Vulnerable ^Filter
    is : ^Wounded
    where : Armor == 0
:: Wounded ^Filter
    is : ^Alive
    where : Life < FullLife
:: Alive ^Filter
    is : ^Player
    where : Life > 0
:: Exposed ^Filter
    is : ^Vulnerable | ^Alive
    where : Armor == 0
:: Player _
    Life : ^Integer
    FullLife : ^Integer
    Armor : ^Integer
:: Ada ^Player
    Life : 5
    FullLife : 10
    Armor : 0
:: Protect ^Action
    target : ^Vulnerable
    change : Armor + 1
)")));
    const auto& rules = world.rules();
    check(world.instances().empty(), "required a live example for discovery");
    check(rules.lineage("Vulnerable") == Names{"Vulnerable", "Wounded", "Alive", "Player"},
          "lost an inherited requirement");
    check(rules.lineage("Exposed") == Names{"Exposed", "Alive", "Player"},
          "inferred a requirement from just one alternative");
    check(rules.functions.at("ReadLife").output == "Integer", "failed to infer a field through a helper");
    rejects([&] { rules.lineage("Protect"); }, "expected a membership or definition, got ^Protect");

    const auto first = world.create("Ada");
    const auto second = world.create("Ada");
    check(std::get<Number>(world.call("ReadLife", {first})) == 5, "lost live identity in a nested call");
    world.apply("Protect", first);
    rejects([&] { world.call("ReadLife", {first}); },
            "test:2: ReadLife.player requires ^Vulnerable, got ; " + first.name);
    check(std::get<Number>(world.call("ReadLife", {second})) == 5, "changed a sibling copy");
    check(world.instance(first).definition == "Ada", "rewrote declared parent");
    check(world.relationships(first).lineage == Names{"Ada", "Player", "Wounded", "Alive"},
          "mixed a lost membership or action into the declared lineage");
}

static void duel(const Document& game, const UniverseSource& source) {
    World world(compile(game, source));
    world.extend(parse(R"(:: CheckGroup -> ^Integer
    ; subject : ^Vitality
    -> subject.Life
:: ReadMissing -> ^Integer
    ; subject : ^Alive
    -> subject.Armor
)"));
    const auto& symbols = world.rules().symbols;
    check(symbols.problem("CheckGroup").find("got ^Vitality") != std::string::npos,
          "used a decision group as a live type");
    check(symbols.problem("ReadMissing").find("Player.Armor") != std::string::npos,
          "missed the source schema of a live input");

    const InstanceId ada{"Ada"};
    const auto query = [&](const std::string& line) { return command(world, {}, line).text; };
    check(world.relationships(ada).lineage == Names{"Player", "Alive"}, "wrong initial lineage");
    check(query("RemainingLife @Ada") == "-> 10\n", "failed to address a live player");
    check(query("@RemainingLife").find("subject : ^Alive\n            ^Player") != std::string::npos,
          "missing declared guarantee");

    world.apply("Hit", ada);
    check(world.relationships(ada).lineage == Names{"Player", "Alive", "Wounded"}, "missing refinement");
    check(query(":relations @Ada") == "@Alive is -> @Ada\n@Wounded is -> @Ada\n"
                                     "@Hit target -> @Ada\n@Heal target -> @Ada\n",
          "relationship direction or role changed");
    const auto live = query("; Ada");
    check(live.find("\n\n    Vitality : ^Alive\n    ^Wounded\n\n    @Hit Ada\n    @Heal Ada\n") !=
          std::string::npos, "mixed membership and action checks");
    check(query("@Heal.target").find("^Wounded") != std::string::npos, "changed the authored target");

    world.apply("Hit", ada);
    check(world.relationships(ada).lineage == Names{"Player", "Critical"}, "kept stale memberships");
    try {
        world.call("RemainingLife", {ada});
        check(false, "accepted a critical player");
    } catch (const UnmetMembership& error) {
        check(std::string(error.what()).find("requires ^Alive, got ; Ada") != std::string::npos,
              "diagnosed the schema instead of the required membership");
    }

    world.apply("Hit", ada);
    check(world.relationships(ada).lineage == Names{"Player", "Dead"}, "lost negative life");
    world.apply("Revive", ada);
    check(query("RemainingLife Ada") == "-> 1\n", "did not regain membership");

    const auto show = [&](std::ostream& out, const InstanceId& id) { inspect(out, world, id); };
    const auto saved = command(world, show, ":state").text;
    check(saved.find("Vitality") == std::string::npos && saved.find("Wounded") == std::string::npos &&
          saved.find("@Heal") == std::string::npos, "saved derived facts");
}

static void helpers() {
    World world(compile(parse(R"(:: Player _
    Life : ^Integer
    Armor : ^Integer
; Bea ^Player
    Life : 5
    Armor : 0
:: Alive ^Filter
    is : ^Player
    where : Life > 0
:: Accept -> ^Boolean
    ; player : ^Alive
    -> true
:: Nested -> ^Boolean
    ; player : ^Player
    -> Accept player
:: Active ^Filter
    is : ^Player
    where : Nested is
:: Safe ^Filter
    is : ^Player
    where : Life == 0 or Nested is
:: Hit ^Action
    target : ^Player
    change : Life - 5
:: Bad -> ^Integer
    ; player : ^Hit
    -> player.Life
:: Cycle ^Filter
    is : ^Player
    where : Circular is
:: Circular -> ^Boolean
    ; player : ^Cycle
    -> true
:: Risk ^Filter
    is : ^Player
    where : 1 / Armor > 0
)")));
    const InstanceId bea{"Bea"};
    const auto& symbols = world.rules().symbols;
    check(symbols.problem("Cycle").find("cyclic") != std::string::npos, "missed a cycle via a helper");
    check(symbols.problem("Bad").find("got ^Hit") != std::string::npos, "allowed an action as a type");

    const auto preview = world.preview("Hit", bea);
    check(preview.membership.size() == 2 && preview.membership.back().selector == "Active",
          "missed the membership demanded by a helper");
    check(world.matches("Active", bea), "preview changed current membership");

    world.apply("Hit", bea);
    const auto result = world.eligibility("Active", bea);
    check(!result.accepted() && result.lineage().back().tests.at(0).back().name == "Alive",
          "missing evidence for a rejected helper call");
    check(world.matches("Safe", bea), "forced a skipped helper");
    const auto relations = world.relationships(bea);
    check(relations.issues.count("Risk") && relations.lineage == Names{"Player", "Safe"},
          "an unrelated predicate fault hid valid relationships");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        const std::string root = argv[1];
        const auto game = duelFixture(root);
        const auto source = readFiles({root + "/universes/strata.strix"});
        discovery();
        duel(game, {});
        duel(game, std::make_shared<strata::Universe>(source));
        helpers();
    });
}
