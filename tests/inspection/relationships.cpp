// Exercise relationship declarations, traversal and open questions without
// a game host. Query results must reuse the same identities as actions.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static World match() {
    return World(compile(parse(R"(card : Scout
owned : ? _.Owner -> @Ada

^Card.Owner : ^Player
^Player.Shield -> ^Shield
^Shield.HP : ^Integer
@card.Owner -> @Ada
@Bea <- @Scout.Controller
@Ada.Neighbor <-> @Bea

:: Card _
:: Unit ^Card
:: Player _
:: Shield _
:: Outpost ^Shield
    HP : 20

; Ada ^Player
    Shield -> @first
; Bea ^Player
    Shield -> @second
; first ^Outpost
; second ^Outpost
; Scout ^Unit
    Owner -> @Ada

:: ShieldHealth -> ^Integer
    ; card : ^Card
    -> card.Owner.Shield.HP

:: Damage ^Action
    target : ^Shield
    change : HP - 5
)")));
}

static void traversal() {
    auto world = match();
    const auto run = [&](const std::string& text) { return command(world, {}, text).text; };
    includes(run("@Scout.Owner.Shield.HP"), ": 20");
    includes(run("ShieldHealth Scout"), "-> 20");
    includes(run("? ^Card.Owner -> _"), "-> ^Player");
    includes(run("? @Scout.Owner -> @Ada"), "-> true");
    includes(run("? @Scout.Owner -> @Bea"), "-> false");
    includes(run("? @Scout.Owner -> _"), "[1] Ada");
    includes(run("? _.Owner -> @Ada"), "[1] Scout");
    includes(run("? @Scout._ -> @Ada"), "@Scout.Owner -> @Ada");
    includes(run("? _.Owner -> _"), "[1]");
    includes(run("? @Scout._ -> _"), "[2]");
    includes(run("? @Bea.Neighbor -> @Ada"), "-> true");
    includes(run("? @Ada.Neighbor <-> @Bea"), "-> true");
    includes(run("? @Bea <- @Scout.Controller"), "-> true");
    includes(run("? _.Owner.Shield -> @first"), "[1] Scout");
    includes(run("owned >> ^Unit"), "[1] Scout");
    includes(run("? _.Owner -> @Ada >> _.Owner.Shield.HP == 20 ?count"), "-> 1");

    const auto observed = world.observe("ShieldHealth", {InstanceId{"Scout"}});
    check(observed.reads.size() == 3, "lost intermediate evidence");
    run("healthy : ? _.Owner.Shield.HP -> 20");
    run("saved : @healthy");
    run("hp : card.Owner.Shield.HP");
    run("before : @hp");
    run("Damage @Scout.Owner.Shield");

    includes(run("@healthy"), "[0]");
    includes(run("@saved"), "[1] Scout");
    includes(run("@hp"), ": 15");
    includes(run("@before"), ": 20");
    includes(run("@Bea.Shield.HP"), ": 20");
    includes(run("ShieldHealth Scout"), "-> 15");
    includes(run(":relations Ada"), "@Scout.Owner -> @Ada");

    run("copy : Scout");
    run("@copy.Friend -> @first");
    run("@copy.Friend -> @second");
    includes(run("? @Scout.Friend -> _"), "[2] first second");
    includes(run("@hp"), ": 15");
    includes(run("owned ?count"), "-> 1");
}

static void inferred(const std::string& root) {
    World world(compile(duelFixture(root)));
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    run("patients : ? @Heal.target -> _");
    includes(run("@patients"), "[1] Bea");
    includes(run("? _.target -> @Bea"), "@Heal.target -> @Bea");
    run(":preview patients >> Heal");
    includes(run("patients ?count"), "-> 1");
    run("? @Heal.target -> _ >> Heal");
    includes(run("patients ?count"), "-> 0");
    run("Hit Ada");
    includes(run("@patients"), "[1] Ada");
}

static void anonymous() {
    World world(compile(parse(":: Person _\n; _ ^Person\n; Ada ^Person")));
    const auto run = [&](const std::string& text) { return command(world, {}, text).text; };
    run("@i1.Friend <-> @Ada");
    includes(run("? @Ada.Friend -> @i1"), "-> true");
    includes(run("? @i1.Friend -> @Ada"), "-> true");
    check(world.openingRequest({"i1"})->name == "_", "lost anonymous spelling");
    check(world.instances().size() == 2, "duplicated anonymous request");

    const auto created = world.create("Person");
    run("@Ada.Friend -> @" + created.name);
    includes(run("? @Ada.Friend -> _"), "[2] i1 " + created.name);
    check(!world.openingRequest(created), "invented an authored declaration");
}

static void realization() {
    const auto setup = parse(R"(:: Player _
    ; Shield : ^Shield
:: Shield _
    Owner : ^Player
; Ada ^Player
    Shield : chosen
; chosen ^Shield
    Owner : Ada
)");
    World world(compile(setup));
    includes(command(world, {}, "Ada.Shield.Owner ?id").text, "; Ada");
    const auto state = command(world, {}, ":state").text;
    auto types = Document(setup.begin(), setup.begin() + 2);
    World restored(compile(types));
    restored.extend(parse(state));
    includes(command(restored, {}, "Ada.Shield.Owner ?id").text, "; Ada");

    rejects([&] { world.extend(parse("@chosen.Owner -> @chosen")); },
            "test:1: @chosen does not satisfy ^Player");
    rejects([&] { World missing(compile(parse(":: P _\n    Child -> ^P\n; p ^P"))); },
            "test:3: missing Child on p");
    includes(command(world, {}, "Ada.Shield.Owner ?id").text, "; Ada");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing Strix root");
        traversal();
        inferred(argv[1]);
        realization();
        anonymous();
    });
}
