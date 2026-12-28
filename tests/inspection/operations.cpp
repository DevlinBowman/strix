// Check the evidence for the exact invocation that produced a preview or
// write. Later edits to the World must leave that explanation intact.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "language/universe/universe.hpp"

using namespace inspection_test;

static std::string render(const Change& change) {
    std::ostringstream out;
    inspect(out, change);
    return out.str();
}

static void inventory(const std::string& path) {
    const auto universe = std::make_shared<strata::Universe>(readFiles({path + "universe.strix"}));
    World world(compile(readFiles({path + "stock.strix"}), universe));
    const InstanceId pen{"pen"};

    const auto forecast = world.preview("Take", pen);
    const auto& change = forecast.change;
    check(change.single().before == Scalar{2} && change.single().proposed == Scalar{-3} && change.single().after == Scalar{0}, "lost the raw proposal");
    check(change.mutation().value == "Count - 5", "lost the authored mutation");
    check(change.policy() && change.policy()->name == "Nonnegative", "lost the policy identity");
    check(change.delta() == -2, "charged for more stock than available");
    check(change.action() == "Take" && change.admission.subject == pen, "lost the request");
    check(change.admission.accepted() && change.single().reads.size() == 1, "missing evidence");
    check(std::get<Number>(change.single().reads.front().value) == 2, "read the projected value");

    const auto expected = R"(Take pen
    subject : @pen

    amount : Count - 5
        Count : 2
        -> -3

    next : @Nonnegative
        current : 2
        proposed : -3
        -> 0

    Count : 2 -> 0
)";
    check(render(change) == expected, "preview did not explain both calculations");
    const auto text = command(world, {}, ":preview Take pen").text;
    includes(text, expected);
    includes(text, "Stocked : true -> false");
    check(!world.instance(pen).changed(), "preview wrote the result");

    auto model = browserFor(world);
    press(model, "a/Take\n\njp");
    check(model.mode == Mode::confirm && model.overlay.text == text, "browser and prompt disagree");
    press(model, "\033");

    const auto taken = world.apply("Take", pen);
    check(taken.delta() == -2 && render(taken) == expected, "lost actual committed effect");
    check(get<Number>(world.instance(pen).fields, "Count") == std::get<Number>(taken.single().after), "receipt disagrees with stock");
    rejects([&] { world.apply("Take", pen); }, "pen not Stocked");

    const auto ink = world.apply("Take", {"ink"});
    check(ink.single().proposed == Scalar{1} && ink.single().after == Scalar{1} && ink.delta() == -5, "wrong unchanged policy result");
    includes(render(ink), "next : @Nonnegative\n        current : 6\n        proposed : 1\n        -> 1");

    world.extend(parse("; paper ^Item\n    Count : 10"));
    check(render(taken) == expected, "re-read current stock after execution");
    std::ostringstream saved;
    preview(saved, forecast);
    check(saved.str() == text, "re-evaluated a saved forecast");
    includes(trace(taken.admission).text, "Count : 2");
}

static void renamed() {
    const auto source = parse(R"(:: Adjustment _
    on : ^Selector
    set : ^Mutation
    finish : @Keep
:: Keep -> ^Integer
    original : ^Integer
    candidate : ^Integer
    -> original
)");
    World world(compile(parse(R"(:: Item _
    Count : ^Integer
; pen ^Item
    Count : 2
; ink ^Item
    Count : 6
:: ReadCount -> ^Integer
    ; item : ^Item
    -> item.Count
:: Copy ^Adjustment
    on : ^Item
    set : Count = ReadCount @ink
)"), std::make_shared<strata::Universe>(source)));

    const auto change = world.apply("Copy", {"pen"});
    check(change.single().proposed == Scalar{6} && change.delta() == 0, "failed to preserve a canceled proposal");
    check(!world.instance({"pen"}).changed(), "no-op changed the baseline");
    const auto text = render(change);
    includes(text, "on : @pen");
    includes(text, "set : Count = ReadCount @ink\n        @ink.Count : 6\n        -> 6");
    excludes(text, "\n        Count : 2");
    includes(text, "finish : @Keep\n        original : 2\n        candidate : 6\n        -> 2");
}

static void assignments() {
    World world(compile(parse(R"(:: Item _
    Count : ^Integer
; box ^Item
    Count : -2147483647
:: Fill ^Action
    target : ^Item
    change : Count = 2147483647
:: Use ^Action
    target : ^Item
    change : Count - 1
)")));
    const InstanceId box{"box"};
    const auto planned = world.preview("Use", box);
    const auto filled = world.apply("Fill", box);
    check(filled.delta() == 4294967294LL, "truncated the difference between valid integers");
    check(filled.single().reads.empty(), "invented a field read for a constant");
    check(!filled.policy(), "invented a policy for an ordinary update");
    check(filled.single().proposed == filled.single().after, "changed the assignment without a policy");
    excludes(render(filled), "next :");

    const auto used = world.apply("Use", box);
    check(used.single().before == filled.single().after && !(used.single().before == planned.change.single().before), "committed stale evidence");
    check(used.single().after == Scalar{2147483646} && used.delta() == -1, "committed wrong amount");
    includes(render(planned.change), "Count : -2147483647\n        -> -2147483648");
}

static void booleans() {
    World world(compile(parse(R"(:: Card _
    Locked : ^Boolean

; card ^Card
    Locked : false

:: Locked ^Filter
    is : ^Card
    where : Locked

:: Flip ^Action
    target : ^Card
    change : Locked = not Locked

:: Set ^Action
    target : ^Card
    value : ^Boolean
    change : Locked = value

:: Invalid ^Action
    target : ^Card
    change : Locked = 1
)")));
    const InstanceId card{"card"};
    const auto forecast = world.preview("Flip", card);
    const auto& change = forecast.change;
    check(change.single().before == Scalar{false} && change.single().proposed == Scalar{true}, "lost Boolean change");
    check(forecast.membership.size() == 1 && forecast.membership.front().matches, "lost projected membership");
    check(!world.instance(card).changed(), "preview mutated the card");
    includes(command(world, {}, ":preview Flip card").text, "^Locked : false -> true");
    rejects([&] { change.delta(); }, "delta requires an integer change");
    includes(world.rules().symbols.problem("Invalid"), "expected ^Boolean");

    world.apply("Flip", card);
    check(world.matches("Locked", card), "failed Boolean assignment");
    world.apply("Set", card, {false});
    check(!world.instance(card).changed(), "lost original Boolean value");
    includes(render(change), "Locked : false -> true");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        inventory(std::string(argv[1]) + "/tests/fixtures/inventory/");
        renamed();
        assignments();
        booleans();
    });
}
