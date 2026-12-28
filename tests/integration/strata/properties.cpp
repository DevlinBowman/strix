// A named outcome has one identity across inspection, calls and selection.
// Keep its supporting reads attached to the subject and state that supplied it.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "application/session/commands.hpp"
#include "language/universe/universe.hpp"

using namespace strix;

static void duel(const Document& game, const UniverseSource& universe) {
    World world(compile(game, universe));
    world.extend(parse(R"(:: IsAlive -> ^Boolean
    state : ^Filter
    -> state == @Alive
:: StillAlive ^Filter
    is : ^Player
    where : IsAlive (VitalityOf is)
:: WatchingBea ^Filter
    is : ^Player
    where : @Bea.Vitality == @Alive
:: Urgent ^Filter
    is : ^Player
    where : Vitality == @Critical
)"));

    const InstanceId ada{"Ada"};
    const InstanceId bea{"Bea"};
    const auto query = [&](const std::string& line) { return command(world, {}, line).text; };
    const auto& rules = world.rules();
    check(rules.functions.at("VitalityOf").output == "Filter", "lost the inferred role");
    check(!rules.catalog.definition("Player").schema.count("Vitality"), "added a field to Player");
    check(query("VitalityOf Ada") == "-> ^Alive\n", "missing Ada's state");
    check(query("VitalityOf Bea") == "-> ^Alive\n", "missing Bea's state");
    check(query("IsAlive @Bea.Vitality") == "-> true\n", "lost outcome identity at a call");
    check(world.call("VitalityOf", {bea}) == Scalar{Reference{"Alive"}}, "returned a label");
    check(world.matches("Alive", bea), "membership disagrees with property");

    const auto first = world.observe("VitalityOf", {ada});
    const auto second = world.observe("VitalityOf", {bea});
    check(first.value == second.value, "same outcome lost its shared identity");
    check(first.decisions.at(0).subject == ada && second.decisions.at(0).subject == bea,
          "merged evidence for two players");
    const auto& read = second.reads.at(0);
    check(read.subject == Scalar{bea} && read.field == "Vitality" && read.value == second.value,
          "lost the property read that produced a result");

    const auto before = trace(second.decisions.at(0)).text;
    check(before.find("Life : 5") != std::string::npos, "missing the deciding value");

    const auto earlier = world.eligibility("StillAlive", bea);
    check(earlier.accepted(), "helper could not consume the property");
    const auto& test = earlier.steps.back();
    const auto& decision = test.tests.at(0).back();
    check(decision.selected == "Alive" && decision.predicates.size() == 3, "lost decision evidence");
    check(test.reads.at(0).field == "Vitality" && test.reads.at(0).subject == Scalar{bea}, "lost subject");

    check(rules.observers(bea, "FullLife").empty(), "watched an unrelated field");
    const auto preview = world.preview("Hit", bea);
    const auto changed = [&](const InstanceId& id, const std::string& name, bool matches) {
        for (const auto& change : preview.membership) {
            if (change.subject == id && change.selector == name) return change.matches == matches;
        }
        return false;
    };

    check(changed(bea, "StillAlive", false), "missed a helper in projection");
    check(changed(bea, "Urgent", true), "missed a direct read in projection");
    check(changed(ada, "WatchingBea", false), "missed a second subject reading Bea");
    check(query("VitalityOf Bea") == "-> ^Alive\n", "preview changed the live result");

    world.apply("Hit", bea);
    check(query("VitalityOf Bea") == "-> ^Critical\n", "stale result after Hit");
    check(query("VitalityOf Ada") == "-> ^Alive\n", "changed a different subject");
    check(query("@Bea.Vitality") == "    @Bea.Vitality : ^Critical\n", "inspection disagrees");
    check(trace(second.decisions.at(0)).text == before, "reran a saved observation");
    const auto current = world.observe("VitalityOf", {bea});
    check(current.decisions.at(0).steps.back().selected == "Critical", "lost the later outcome");
    check(!world.instance(bea).find("Vitality"), "persisted a computed property");
    check(!world.matches("StillAlive", bea) && world.matches("Urgent", bea), "wrong membership");
    check(!world.matches("WatchingBea", ada), "stale addressed read");
    check(std::get<Number>(decision.reads.at(0).value) == 5, "rewrote earlier evidence");
    check(std::get<Reference>(test.reads.at(0).value).name == "Alive", "rewrote earlier result");
}

static void boundaries() {
    World world(compile(parse(R"(:: Read -> _
    ; subject : ^Player
    -> subject.Rank
:: Player _
    Life : ^Integer
; Bea ^Player
    Life : 0
:: Active ^Filter
    is : ^Player
    where : Life > 0
:: Rank ^Filter
    is : ^Active
    Low : Life < 5
    High : else
:: Bad ^Action
    target : ^Player
    change : Rank = 1
:: Broken -> ^Integer
    ; subject : ^Player
    -> subject.Rank
:: Cycle ^Filter
    is : ^Player
    First : Via is == @First
    Second : else
:: Via -> _
    ; subject : ^Player
    -> subject.Cycle
:: NoSubject -> _
    -> @Player.Rank
:: Rock _
    Rank : ^Integer
; Stone ^Rock
    Rank : 8
:: Stored -> _
    ; subject : ^Rock
    -> subject.Rank
)")));
    const auto& symbols = world.rules().symbols;
    check(symbols.problem("Bad").find("read-only") != std::string::npos, "allowed a property write");
    check(symbols.problem("Broken").find("incompatible") != std::string::npos, "ignored a type error");
    check(symbols.problem("Cycle").find("cyclic") != std::string::npos, "missed recursion through a helper");
    check(!symbols.problem("Via").empty(), "did not propagate a blocked decision");
    check(!symbols.problem("NoSubject").empty(), "derived a live outcome on a definition");
    check(world.state("Rank", {"Bea"}).empty(), "classified an ineligible subject");
    rejects([&] { world.call("Read", {InstanceId{"Bea"}}); }, "test:3: no Rank for ; Bea");
    check(world.call("Stored", {InstanceId{"Stone"}}) == Scalar{Number{8}}, "obscured stored data");
}

static void inventory(const std::string& root) {
    const auto path = root + "/tests/fixtures/inventory/";
    const auto universe = std::make_shared<strata::Universe>(readFiles({path + "universe.strix"}));
    World world(compile(readFiles({path + "stock.strix"}), universe));
    world.extend(parse(R"(:: Supply ^Exclusion
    from : ^Item
    Scarce : Count >= 3
    Plenty : else
:: SupplyOf -> _
    ; item : ^Item
    -> item.Supply
)"));

    const auto& function = world.rules().functions.at("SupplyOf");
    check(function.output == "Exclusion", "assumed a native role");
    const InstanceId pen{"pen"};
    check(world.call("SupplyOf", {pen}) == Scalar{Reference{"Scarce"}}, "ignored exclusion policy");
    world.apply("Refill", pen);
    check(world.call("SupplyOf", {pen}) == Scalar{Reference{"Plenty"}}, "lost the fallback");
}

static void conflicts() {
    for (const bool overlap : {false, true}) {
        const auto states = overlap ? "Up : Life >= Limit\nDown : Life <= Limit" :
                                      "Up : Life > Limit\nDown : Life < Limit";
        const std::string source = R"(:: Member -> _
    ; player : ^Player
    -> player.Status
:: Player _
    Life : ^Integer
    Limit : ^Integer
; Ada ^Player
    Life : 5
    Limit : 5
:: Status ^Filter
    is : ^Player
)";
        World world(compile(parse(source + states)));
        const auto why = overlap ? "test:10: overlap ^Up ^Down for ; Ada" : "test:10: gap for ; Ada";
        rejects([&] { world.call("Member", {InstanceId{"Ada"}}); }, why);
    }
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        const std::string root = argv[1];
        const auto game = duelFixture(root);
        const auto source = readFiles({root + "/universes/strata.strix"});
        duel(game, {});
        duel(game, std::make_shared<strata::Universe>(source));
        boundaries();
        inventory(root);
        conflicts();
    });
}
