// Exercise guarantees through the ordinary selection, preview, execution and extension paths.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "inspection/annotations.hpp"
#include "language/universe/universe.hpp"

using namespace inspection_test;

template<class Run>
static Diagnostic refused(Run run) {
    try {
        run();
    } catch (const Failure& failure) {
        check(failure.diagnostic.type == "InvariantViolation", describe(failure.diagnostic));
        return failure.diagnostic;
    }
    throw std::runtime_error("expected a conflict");
}

static void containment(const std::string& root) {
    World world(compile(readFiles({root + "/tests/fixtures/diagnostics/containment.strix"})));
    const auto before = world.instance({"A"}).fields;
    check(before.size() == 2 && !world.rules().symbols.find("Message"), "annotations leaked");
    check(inspection::tagged(world, "%Container") == std::vector<std::string>{"ContainmentRule"}, "missing tag");

    const auto preview = refused([&] { world.preview("EnableC", {"A"}); });
    const auto result = refused([&] { world.apply("EnableC", {"A"}); });
    check(describe(preview) == describe(result), "different preview evidence");
    check(result.origin.path == "ContainmentRule.where", "lost predicate");
    check(result.subject == "A" && result.change == "EnableC.change", "lost change");
    check(result.message.path == "ContainmentRule.-Message", "lost explanation");
    check(world.instance({"A"}).fields == before, "rejected write was published");

    world.apply("RemoveB", {"A"});
    world.apply("EnableC", {"A"});
    check(get<bool>(world.instance({"A"}).fields, "C"), "valid action refused");
    includes(describe(result), "false -> true");
    includes(describe(result), "C cannot be enabled");
}

static void indirect() {
    World world(compile(parse(R"(:: Switch _
    On : ^Boolean

:: Device _
    ; Control : ^Switch

:: Locked ^Invariant
    is : ^Device
    where : not Control.On
        - Message : 'Locked by device'
    - Message : "General lock"

:: Enable ^Action
    target : ^Switch
    change : On = true

; Toggle ^Switch
    On : false

; A ^Device
    Control : Toggle
)")));
    const auto result = refused([&] { world.apply("Enable", {"Toggle"}); });
    check(result.subject == "A", "validated only the mutated subject");
    check(result.explanation == "Locked by device", "binding did not take precedence");
    check(result.message.path == "Locked.where.-Message", "lost binding message");
    includes(describe(result), "@Toggle.On");
    check(!get<bool>(world.instance({"Toggle"}).fields, "On"), "indirect change leaked");
}

static void realization() {
    const auto rules = R"(:: Unit _
    Life : ^Integer
:: Positive ^Invariant
    is : ^Unit
    where : Life > 0
)";
    const auto invalid = parse("; invalid ^Unit\n    Life : 0");
    World world(compile(parse(rules)));
    const auto result = refused([&] { world.instantiate(invalid.front()); });
    check(result.message.path == "Strix.Conflict.-Message", "missing inherited default");
    check(result.message.layer == Layer::strix && result.layer == Layer::world, "wrong layer");
    refused([&] { world.extend(invalid); });
    check(world.instances().empty(), "failed realization changed population");
    refused([&] { World opening(compile(parse(std::string(rules) + "; bad ^Unit\n    Life : 0"))); });

    world.extend(parse("; good ^Unit\n    Life : 2"));
    refused([&] { world.extend(parse(":: Limit ^Invariant\n    is : ^Unit\n    where : Life < 2")); });
    check(!world.rules().symbols.find("Limit"), "failed extension published a new contract");

    World design(compile(parse(std::string(rules) + R"(
:: Impossible ^Invariant
    is : ^Unit
    where : Life > 0 and Life == 0
)")));
    const auto conflict = design.rules().symbols.diagnostic("Impossible");
    check(conflict && conflict->type == "Contradiction", "missed impossible interval");
}

static void inherited() {
    const auto universe = std::make_shared<strata::Universe>(parse(R"(:: Invariant _
    is : ^Selector
    where : ^Predicate
    - Message : "Universal guarantee"
)"));
    World world(compile(parse(R"(:: Shape _
    Count : ^Integer
:: Limited ^Invariant
    is : ^Shape
    where : Count <= 1
)"), universe));
    const auto finding = refused([&] { world.extend(parse("; invalid ^Shape\n    Count : 2")); });
    check(finding.layer == Layer::world && finding.message.layer == Layer::universe, "lost message owner");
    check(finding.explanation == "Universal guarantee", "ignored inherited metadata");
}

static void transfer(const std::string& root) {
    const auto universe = std::make_shared<strata::Universe>(readFiles({root + "/universes/strata.strix"}));
    World world(compile(parse(R"(:: Zone _
:: SharedZone ^Zone
:: Draw ^SharedZone
    Opening : ^Card
:: Discard ^SharedZone
:: Card _
    Life : ^Integer
:: Move _
:: Actor _
    Shift : @Move

; hand ^Draw
    Opening : @Card
; bin ^Discard
; card ^Card
    Life : 1
; player ^Actor
)"), universe));
    world.extend(parse(R"(:: MustRemain ^Invariant
    is : ^Card
    where : Location == @Draw or Life > 1
)"));

    Transfer move{"Draw", "Discard", Transfer::Pick::first};
    move.effect = [](const World&, const Movement& movement, const std::vector<Scalar>&) {
        return std::vector<Assignment>{{movement.member, "Life", 0}};
    };
    world.bindTransfer("Move", move);

    for (const auto mode : {Execution::preview, Execution::apply}) {
        const auto finding = refused([&] { world.perform({"player"}, "Shift", {}, mode); });
        check(finding.change == "player.Shift", "lost transfer address");
        includes(describe(finding), "@hand -> @bin");
        includes(describe(finding), "1 -> 0");
        check(world.zones().containing({"card"})->id.name == "hand", "transfer leaked movement");
        check(get<Number>(world.instance({"card"}).fields, "Life") == 1, "transfer leaked field change");
    }
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        containment(argv[1]);
        indirect();
        realization();
        inherited();
        transfer(argv[1]);
    });
}
