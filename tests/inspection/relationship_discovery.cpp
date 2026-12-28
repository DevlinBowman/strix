// Check that consumers expose obligations before declarations arrive and
// that linked paths keep their evidence through projection and realization.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void discovery() {
    World world(compile(parse(R"(:: ShieldHealth -> ^Integer
    ; card : ^Card
    -> card.Owner.Shield.HP
)")));
    const auto inspect = [&] { return command(world, {}, "@ShieldHealth").text; };
    includes(inspect(), "card.Owner.Shield.HP : ^Integer");

    world.extend(parse(":: Card _\n:: Player _\n^Card.Owner -> ^Player"));
    includes(inspect(), "card.Owner : ^Player");
    includes(inspect(), "card.Owner.Shield : _");

    world.extend(parse(":: Shield _\n^Player.Shield -> ^Shield"));
    includes(inspect(), "card.Owner.Shield : ^Shield");
    includes(world.rules().symbols.problem("ShieldHealth"), "Shield.HP");

    world.extend(parse(R"(^Shield.HP : ^Integer
; Outpost_1 ^Shield
    HP : 20
; Ada ^Player
    Shield -> @Outpost_1
; guard ^Card
    Owner -> @Ada
:: Full ^Filter
    is : ^Card
    where : ShieldHealth is == 20
:: Hit ^Action
    target : ^Shield
    change : HP - 1
)"));
    check(world.rules().symbols.problem("ShieldHealth").empty(), "kept stale obligations");
    check(world.matches("Full", {"guard"}), "unresolved function path");
    const auto preview = world.preview("Hit", {"Outpost_1"});
    check(preview.membership.size() == 1, "missing indirect impact");
    check(preview.membership.front().subject.name == "guard", "wrong observer");
    check(world.matches("Full", {"guard"}), "preview applied");
    world.apply("Hit", {"Outpost_1"});
    check(!world.matches("Full", {"guard"}), "stale path");
}

static void requirements() {
    World world(compile(parse(R"(:: Player _
:: Card _
    Active : ^Boolean
:: Permanent ^Filter
    is : ^Card
    where : Active
^Permanent.Controller -> ^Player

; Ada ^Player
; guard ^Card
    Active : true
    Controller -> @Ada
; other ^Card
    Active : false

:: Activate ^Action
    target : ^Card
    change : Active = true
)")));
    check(world.matches("Permanent", {"guard"}), "valid role failed");
    check(!world.matches("Permanent", {"other"}), "imposed requirement outside role");
    includes(command(world, {}, "? ^Permanent.Controller -> _").text, "-> ^Player");
    includes(command(world, {}, "? ^Permanent._ -> _").text, "^Permanent.Controller -> ^Player");
    rejects([&] { world.apply("Activate", {"other"}); },
            "test:7: Permanent requires other.Controller -> ^Player");
    check(!world.instance({"other"}).changed(), "accepted partial change");
}

static void conditionalTypes() {
    World world(compile(parse(R"(:: Player _
    Life : ^Integer
:: Card _
    Active : ^Boolean
:: Permanent ^Filter
    is : ^Card
    where : Active
^Permanent.Controller -> ^Player
:: Unit ^Filter
    is : ^Permanent
    where : Controller.Life > 0
:: UnitHealth -> ^Integer
    ; unit : ^Unit
    -> unit.Controller.Life
:: CardHealth -> ^Integer
    ; card : ^Card
    -> card.Controller.Life
; Ada ^Player
    Life : 11
; card ^Card
    Active : true
    Controller -> @Ada
)")));
    const auto run = [&](const std::string& text) { return command(world, {}, text).text; };
    includes(run("@UnitHealth"), "unit.Controller : ^Player");
    includes(run("@CardHealth"), "card.Controller : _");
    includes(run("? ^Unit.Controller.Life -> _"), "-> ^Integer");
    includes(run("UnitHealth card"), "-> 11");
}

static void changingControl() {
    World world(compile(parse(R"(:: Player _
:: Captain ^Player
    Rank : ^Integer
:: Card _
    ; Controller : ^Player
    Active : ^Boolean
:: Permanent ^Filter
    is : ^Card
    where : Active
^Permanent.Controller -> ^Captain
:: ChangeControl ^Action
    target : ^Card
    ; player : ^Player
    change : Controller = player
:: Rank -> ^Integer
    ; unit : ^Permanent
    -> unit.Controller.Rank
; Ada ^Captain
    Rank : 3
; Bea ^Player
; guard ^Card
    Controller -> @Ada
    Active : true
)")));
    const auto run = [&](const std::string& text) { return command(world, {}, text).text; };
    includes(run("@Rank"), "unit.Controller : ^Captain");
    includes(run("Rank guard"), "-> 3");

    const auto refusal = "test:10: guard.Controller requires ^Captain for Permanent";
    rejects([&] { run(":preview ChangeControl guard Bea"); }, refusal);
    rejects([&] { run("ChangeControl guard Bea"); }, refusal);
    rejects([&] { run("ChangeControl guard @Player"); },
            "test:13: ChangeControl.player requires a live instance");
    rejects([&] { run("ChangeControl guard guard"); },
            "test:13: ChangeControl.player expected ^Player, got ^Card");
    includes(run("? @guard.Controller -> @Ada"), "-> true");
    check(!world.instance({"guard"}).changed(), "failed change replaced the controller");
}

static void unresolved() {
    World world(compile(parse(R"(:: Player _
:: Card _
    ; Owner : ^Player
; card ^Card
    Owner -> @Ada
)")));
    check(world.pending().size() == 1, "missing endpoint treated as a negative");
    rejects([&] { command(world, {}, "? _.Owner -> _"); }, "; card.Owner -> @Ada [undefined]");
    world.extend(parse("; Ada ^Player"));
    includes(command(world, {}, "? _.Owner -> @Ada").text, "[1] card");
    world.extend(parse("; Bea ^Player"));
    rejects([&] { world.extend(parse("@card.Owner -> @Bea")); },
            "test:1: conflicting Owner, first at test:5");
    includes(command(world, {}, "? @card.Owner -> @Ada").text, "-> true");
}

int main() {
    return verify([] {
        discovery();
        requirements();
        unresolved();
        conditionalTypes();
        changingControl();
    });
}
