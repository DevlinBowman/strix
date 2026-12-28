// A parent step follows the actual definition, independent of the copy's
// current value, its opening override, and its changing memberships.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "language/universe/universe.hpp"

using namespace inspection_test;

static void lineage(const Document& game, const UniverseSource& source) {
    World world(compile(game, source));
    world.extend(parse(R"(:: Bea ^Player
    Life : 6
; Bea_1 ^Bea
    Life : 4
:: DefinedLife -> _
    ; player : ^Player
    -> @player.^.Life
:: Direct -> _
    -> @Ada_2.^.Life
:: Definition -> ^Player
    ; player : ^Player
    -> @player.^
)"));

    const InstanceId bea{"Bea_1"};
    check(world.matches("Wounded", bea), "opening override hid definition");
    check(std::get<Reference>(world.call("Definition", {bea})).name == "Bea", "lost parent");
    check(std::get<Number>(world.call("DefinedLife", {bea})) == 6, "used opening override");
    check(world.rules().functions.at("DefinedLife").output == "Integer", "missing parent type");

    const auto inspectOne = [&](const std::string& query) {
        return command(world, {}, query).text;
    };
    includes(inspectOne("@Bea_1.^"), ":: Bea ^Player");
    includes(inspectOne("@Bea_1.^.Life"), ": 6");
    includes(inspectOne("@Bea_1.^.^.Life"), ": ^Integer");
    includes(inspectOne("@Bea_1.Life"), ": 4");
    includes(inspectOne("Restore @Bea_1"), "* Life : 6");
    includes(inspectOne("@Wounded @Bea_1"), "Wounded Bea_1 : false");

    includes(inspectOne(":preview Hit @Ada_2"), "Wounded : false -> true");
    includes(inspectOne("Hit @Ada_2"), "* Life : 5");
    includes(inspectOne("@Ada_2.Life"), ": 5");
    includes(inspectOne("@Ada_2.^.Life"), ": 10");
    includes(inspectOne("@Ada_1.Life"), ": 10");
    includes(inspectOne("DefinedLife @Ada_2"), "-> 10");
    check(std::get<Number>(world.call("Direct")) == 10, "followed live value");
    includes(inspectOne("@Wounded Ada_2"), ":: Ada ^Player");
    includes(inspectOne("Restore Ada_2"), "Life : 10");
    check(!world.instance({"Ada_2"}).changed(), "restore lost opening marker");

    rejects([&] { inspectOne("@Player.^"); }, "no parent on @Player");
    rejects([&] { inspectOne("Hit @Ada"); }, "expected an instance at @Ada");
    rejects([&] { inspectOne("@Ada_1.Missing"); }, "missing field at @Ada_1.Missing");
}

static void realization() {
    World world(compile(parse(R"(:: Character _
    Life : ^Integer
    FullLife : ^Integer

:: Player ^Character
    Life : 10
    FullLife : 10

:: Hit ^Action
    target : ^Player
    change : Life - 1

; Ada ^Player
    Life : 7
)")));

    const InstanceId ada{"Ada"};
    const Source input{"<host>"};
    const auto other = world.instantiate({input, true, "_", "Player", {
        {input, "Life", "7", {}}
    }});

    const auto& opening = world.instance(ada);
    const auto& supplied = world.instance(other);
    check(opening.fields == supplied.fields, "source and host realized different values");
    check(opening.definition == supplied.definition, "source and host disagree on lineage");
    check(!world.rules().catalog.knows("Ada"), "opening invented an Ada definition");
    check(!opening.changed(), "opening value counted as an edit");

    includes(command(world, {}, "@Ada.^").text, ":: Player ^Character");
    includes(command(world, {}, "@Ada.^.Life").text, ": 10");
    includes(command(world, {}, "; Ada Life").text, ": 7");
    includes(command(world, {}, "; Ada FullLife").text, ": 10");

    world.apply("Hit", ada);
    includes(command(world, {}, "; Ada Life").text, "* Life : 6");
    includes(command(world, {}, "@Ada.^.Life").text, ": 10");
    check(get<Number>(supplied.fields, "Life") == 7, "hit changed a sibling");
    check(world.instances().size() == 2, "inspection created another instance");
}

static void qualifiedName() {
    World world(compile(parse(R"(:: Player _
:: Outpost _
    HP : ^Integer

; Ada ^Player
; Ada.Shield ^Outpost
    HP : 20
)")));

    includes(command(world, {}, "; Ada.Shield HP").text, ": 20");
    includes(command(world, {}, "Ada ?has Shield").text, "-> false");
    rejects([&] { command(world, {}, "; Ada.Shield ^Outpost"); }, "expected ; id [field]");
    rejects([&] { command(world, {}, ";"); }, "expected ; id [field]");
    check(world.instances().size() == 2, "prompt realized a declaration");
}

static void collisions() {
    World world(compile(parse(R"(:: Player _
    Life : ^Integer
:: Ada ^Player
    Life : 10
; Ada ^Ada
    Life : 7
:: i1 ^Ada
:: Default -> _
    -> @Ada.Life
)")));
    includes(command(world, {}, "@Ada").text, ":: Ada ^Player");
    includes(command(world, {}, "@Ada.Life").text, ": 10");
    includes(command(world, {}, "; Ada Life").text, ": 7");
    check(std::get<Number>(world.call("Default")) == 10, "path switched identities");
    check(world.create("Ada").name != "i1", "generated an unreachable instance");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing root");
        const std::string root = argv[1];
        const auto game = readFiles({root + "/tests/fixtures/lineage.strix"});
        const auto module = readFiles({root + "/universes/strata.strix"});
        lineage(game, {});
        lineage(game, std::make_shared<strata::Universe>(module));
        realization();
        qualifiedName();
        collisions();
    });
}
