// Exercise one proposal through Discovery, inspection and both publication paths.
// Every expression must observe the same established subject, even through a helper.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "language/universe/universe.hpp"

using namespace inspection_test;

static void rotation(const std::string& root) {
    World world(compile(readFiles({root + "/tests/fixtures/actions/rotation.strix"})));
    const InstanceId ada{"Ada"};
    const auto& piece = world.instance(ada);

    InputLog log;
    const auto preview = log.submit(world, {}, ":preview TurnRight Ada").text;
    includes(preview, "FacingX : 0 -> 1");
    includes(preview, "FacingY : 1 -> 0");
    includes(preview, "Turns : 0 -> 1");
    check(preview.find("North") == preview.rfind("North"), "reported a membership twice");
    includes(preview, "North : true -> false");
    check(!piece.changed(), "preview published a partial turn");

    const auto right = world.apply("TurnRight", ada);
    check(right.writes.size() == 3, "missing a consequence");
    check(right.writes.at(1).reads.at(0).value == Scalar{0}, "read the projected X");
    check(get<Number>(piece.fields, "FacingY") == 0, "incorrect rotation");
    rejects([&] { right.delta(); }, "expected exactly one mutation");

    world.apply("TurnLeft", ada);
    check(!piece.changed("FacingX") && !piece.changed("FacingY"), "inverse left stale state");
    check(get<Number>(piece.fields, "Turns") == 2, "lost a turn");
    rejects([&] { world.apply("TurnRight", ada); }, "Ada not CanTurn");

    includes(log.at("1").evidence.text, "Turns : 0 -> 1");
    includes(command(world, {}, "@TurnRight").text, "Turns : ^Integer");
    includes(command(world, {}, "@TurnRight.change").text, "        FacingY = -FacingX");
    includes(command(world, {}, ":describe @TurnLeft").text, "increasing Turns by 1");
}

static void assigned(const std::string& root) {
    const auto universe = std::make_shared<strata::Universe>(readFiles({root + "/universes/strata.strix"}));
    World world(compile(readFiles({root + "/tests/fixtures/actions/rotation.strix"}), universe));
    world.extend(parse(R"(:: Zone _
:: SharedZone ^Zone
:: Board ^SharedZone
    Opening : ^Piece
:: Player _
    Rotate : @TurnRight
; board ^Board
    Opening : @Piece
; player ^Player
:: ReverseOrder ^Action
    target : ^CanTurn
    change : Turns + 1 | FacingY = -FacingX | FacingX = FacingY
)"));
    World reordered = world;
    reordered.apply("ReverseOrder", {"Ada"});

    world.bindTransfer("TurnRight", {"Board", "Board", Transfer::Pick::chosen});
    const InstanceId id{"Ada"};
    const auto direct = command(world, {}, ":preview TurnRight Ada").text;
    includes(direct, "FacingX : 0 -> 1");
    check(!world.instance(id).changed(), "implicit route published a preview");

    const auto preview = world.perform({"player"}, "Rotate", id, Execution::preview);
    check(std::get<Movement>(preview.effect).writes.size() == 3, "zone route lost mutations");
    check(!world.instance(id).changed(), "zone preview was published");

    world.perform({"player"}, "Rotate", id, Execution::apply);
    check(world.instance(id).fields == reordered.instance(id).fields, "order or routing changed the result");
}

static void proposal() {
    World world(compile(parse(R"(:: Unit _
    X : ^Integer
    Y : ^Integer
    Used : ^Boolean
    ; Owner : ^Player
:: Player _
:: Cell _
    X : ^Integer
    Y : ^Integer
:: Same ^Invariant
    is : ^Unit
    where : X == Y
:: Original -> ^Boolean
    ; unit : ^Unit
    -> unit.X == 1
:: Move ^Action
    target : ^Unit
    ; destination : ^Cell
    ; player : ^Player
    divisor : ^Integer
    change :
        X = destination.X
        Used = Original target
        Owner = player
        Y = destination.Y / divisor
; A ^Player
; B ^Player
; C ^Unit
    X : 1
    Y : 1
    Used : false
    Owner : A
; P ^Cell
    X : 2
    Y : 2
)")));
    const InstanceId id{"C"};
    const auto& unit = world.instance(id);
    const auto before = unit.fields;
    const auto attempt = [&](int divisor, const std::string& type) {
        const std::vector<Scalar> inputs{InstanceId{"P"}, InstanceId{"B"}, divisor};
        for (const auto mode : {Execution::preview, Execution::apply}) {
            try {
                if (mode == Execution::preview) world.preview("Move", id, inputs);
                else world.apply("Move", id, inputs);
                throw std::runtime_error("expected " + type);
            } catch (const Failure& error) {
                const auto& finding = error.diagnostic;
                check(finding.type == type, describe(finding));
                if (divisor) check(finding.change == "Move.change", "lost invariant change address");
                else check(finding.origin.path == "Move.change", "lost expression origin");
            }
            check(unit.fields == before && !unit.changed(), "rejected proposal changed its subject");
        }
    };

    attempt(0, "DivisionByZero");
    attempt(2, "InvariantViolation");
    const auto move = world.apply("Move", id, {InstanceId{"P"}, InstanceId{"B"}, 1});
    check(move.writes.size() == 4 && get<bool>(unit.fields, "Used"), "helper read staged state");
    check(get<InstanceId>(unit.fields, "Owner") == InstanceId{"B"}, "live link missing");
    check(get<Number>(unit.fields, "Y") == 2, "wrong destination");
}

static void discovery() {
    World world(compile(parse(R"(:: Item _
    X : ^Integer
    Y : ^Integer
:: Duplicate ^Action
    target : ^Item
    change : X = 0 | target.X + 1
:: Invalid ^Action
    target : ^Item
    change :
        X = 1
        Y = 1 / 0
:: Nested ^Action
    target : ^Item
    change : X = #+(1 | 2) | Y = #"a|b"
; item ^Item
    X : 0
    Y : 0
)")));
    const auto duplicate = world.rules().symbols.diagnostic("Duplicate");
    check(duplicate && duplicate->origin.path == "Duplicate.change", "accepted duplicate destination");
    const auto invalid = world.rules().symbols.diagnostic("Invalid");
    check(invalid && invalid->type == "DivisionByZero" && invalid->origin.at.line == 11,
          "missed a later row in Discovery");

    const auto change = world.apply("Nested", {"item"});
    check(change.writes.at(0).after == Scalar{2} && change.writes.at(1).after == Scalar{3},
          "split inner separators");
    rejects([] { compile(parse(":: Empty ^Action\ntarget : ^Item\nchange :")); },
            "test:3: expected at least one mutation in change");
}

static void policies(const std::string& root) {
    const auto universe = std::make_shared<strata::Universe>(readFiles({root + "/tests/fixtures/inventory/universe.strix"}));
    World world(compile(parse(R"(:: Stock _
    A : ^Integer
    B : ^Integer
:: Take ^Adjustment
    subject : ^Stock
    amount :
        A - 2
        B - 2
; stock ^Stock
    A : 1
    B : 4
)"), universe));

    const auto take = world.apply("Take", {"stock"});
    check(take.writes.at(0).proposed == Scalar{-1} && take.writes.at(0).after == Scalar{0}, "missing policy");
    check(take.writes.at(1).after == Scalar{2}, "wrong policy inputs");
}

int main(int, char** argv) {
    return verify([&] {
        rotation(argv[1]);
        assigned(argv[1]);
        proposal();
        discovery();
        policies(argv[1]);
    });
}
