// A question selects through the same rules in source, the prompt and an
// iterator. Only an explicit final action may publish changes.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void population() {
    World world(compile(parse(R"(everyone : ?
opening : @(?)
:: Player _
:: Card _
    HP : ^Integer
)")));
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    includes(run("?"), "[0]");
    includes(run("? 2 + 2 == 4"), "-> true");
    includes(run("? ?count"), "-> 0");

    world.extend(parse("; Ada ^Player\n; guard ^Card\n    HP : 3"));
    includes(run("?"), "[2] Ada guard");
    includes(run("@everyone"), "[2] Ada guard");
    includes(run("@opening"), "[0]");
    includes(run("? _.HP < 4"), "[1] guard");
    includes(run("? ^Player or _.HP < 4"), "[2] Ada guard");
    includes(run("? ^Card and _.HP < 4 ?lowest HP"), "-> ; guard");
    includes(run("? >> ^Player"), "[1] Ada");

    const auto generated = world.create("Player");
    includes(run("everyone ?count"), "-> 3");
    includes(run("? ^Player"), "[2] Ada " + generated.name);
    rejects([&] { run("? ^Missing"); }, "unknown selector Missing");
    rejects([&] { run("? _.HP / 0 > 1"); }, "<input>: division by zero");
}

static void named() {
    World world(compile(parse(R"(available : ? CanTurn
:: CanTurn ? ^Eligible and _.Turns < 2
:: Expanded ^Filter
    is : ^Eligible
    where : Turns < 2
:: Rotate ^Action
    target : ^CanTurn
    change : Turns + 1

:: Eligible ? ^Card and not _.Locked
:: ReadyCard ? ^Eligible
:: Either ? ^Eligible and (_.Turns == 0 or _.Turns == 2)
:: Card _
    Turns : ^Integer
    Locked : ^Boolean
; guard ^Card
    Turns : 0
    Locked : false
; resting ^Card
    Turns : 0
    Locked : true
)")));
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    const auto source = run("@CanTurn");
    includes(source, ":: CanTurn ? ^Eligible and _.Turns < 2");
    excludes(source, "where : _.Turns");
    includes(source, "^Eligible");
    check(world.rules().selector("CanTurn") == "Eligible", "lost eligibility prerequisite");
    includes(run("? ^ReadyCard"), "[1] guard");
    includes(run("? ^Either"), "[1] guard");
    includes(run(":preview ? CanTurn >> Rotate"), "Rotate guard");

    const auto blocked = world.eligibility("CanTurn", {"resting"});
    check(!blocked.accepted() && blocked.lineage().back().reads.empty(), "read Turns despite failed Eligible");
    includes(trace(blocked).text, ":: CanTurn ? ^Eligible and _.Turns < 2");

    for (int turns = 0; turns <= 2; ++turns) {
        const auto expected = turns < 2 ? "[1] guard" : "[0]";
        includes(run("@available"), expected);
        includes(run("? ^CanTurn ?count"), turns < 2 ? "-> 1" : "-> 0");
        check(world.matches("CanTurn", {"guard"}) == world.matches("Expanded", {"guard"}),
              "compact and expanded rules disagree");
        if (turns < 2) run("Rotate guard");
    }

    includes(run("? ^Either"), "[1] guard");
    world.extend(parse(":: Spent ? ^ReadyCard and not ^CanTurn"));
    includes(run("? ^Spent"), "[1] guard");
    rejects([] { parse(":: Bad ? _.Turns < 2"); }, "test:1: expected ^Selector after ?");
    rejects([] { parse(":: Bad ? ^Card and"); }, "test:1: expected and followed by a predicate");
    rejects([] { parse(":: Bad ? ^Card and _.Turns == 1 or _.Turns == 2"); },
            "test:1: group alternatives after the selector as ^Selector and (a or b)");
}

static void duel(const std::string& root) {
    auto data = parse(R"(patients : ? Heal
wounded : ? ^Alive and _.Life < _.FullLife
initial : @(? Wounded)
hurting : ? @Bea.Life < @Bea.FullLife
before : @hurting
)");
    const auto rules = duelFixture(root);
    data.insert(data.end(), rules.begin(), rules.end());
    World world(compile(data));
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    const auto matches = [&](const std::string& source) {
        return std::get<InstanceList>(world.answer(request(source)));
    };

    const auto bea = InstanceList{{"Bea"}};
    for (const auto query : {"? Heal", "? Wounded", "? ^Wounded", "? @Heal.target -> _",
                             "? ^Alive and _.Life < _.FullLife", "patients", "wounded"}) {
        check(matches(query) == bea, std::string("wrong selection for ") + query);
    }
    includes(run("? Heal"), "; Bea ^Player");
    includes(run("? Heal ?count"), "-> 1");
    includes(run("? ^Alive and (_.Life < _.FullLife or _.Life == 10)"), "[2] Ada Bea");
    includes(run("@hurting"), "true");
    includes(run(":preview ? ^Alive and _.Life < _.FullLife >> Heal"), "Heal Bea");
    check(!world.instance({"Bea"}).changed(), "question or preview applied an action");

    run("? ^Alive and _.Life < _.FullLife >> Heal");
    includes(run("@hurting"), "false");
    includes(run("@before"), "true");
    includes(run("@patients"), "[0]");
    includes(run("@wounded"), "[0]");
    includes(run("@initial"), "[1] Bea");
    includes(run("? Heal"), "(none)");

    run("Hit Ada");
    includes(run("@patients"), "[1] Ada");
    includes(run("? _.Life < 10 >> ^Wounded ?count"), "-> 1");
    rejects([&] { run("? @Ada.Life < 10 >> Heal"); }, "expected a population of live individuals");
    includes(run("patients >> Heal"), "Heal Ada");
    check(matches("? Heal").empty(), "stale action eligibility");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing Strix root");
        population();
        named();
        duel(argv[1]);
    });
}
