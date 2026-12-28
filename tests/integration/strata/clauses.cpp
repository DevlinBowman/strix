// A rule uses the same arithmetic, functions, symbol evidence and instance
// reads as a standalone computation. Verify both policies on the same sources.
#include "compiler/compile.hpp"
#include "discovery/rules/consequences.hpp"
#include "check.hpp"
#include "runtime/world.hpp"
#include "language/universe/universe.hpp"

using namespace strix;

static void expressions(const UniverseSource& source) {
    World world(compile(parse(R"(:: Unit _
Life : ^Integer
Power : ^Integer
Armor : ^Integer
Shielded : ^Boolean

:: Alive ^Filter
is : ^Unit
where : Positive is
:: Wounded ^Filter
is : ^Alive
where : Life <= 5 and Life < Power and not Shielded
:: Hit ^Action
target : ^Alive
change : Life - Damage target
:: Risky ^Action
target : ^Alive
change : Life - (Power / (Armor - 3))

:: Damage -> _
; target : ^Unit
-> target.Power - target.Armor
:: Positive -> ^Boolean
x : _
-> Test x
:: Test -> ^Boolean
; x : _
alias : x
-> alias.Life > 0

; Ada ^Unit
Life : 10
Power : 8
Armor : 3
Shielded : false
)"), source));

    const InstanceId ada{"Ada"};
    const auto& fields = world.instance(ada).fields;
    check(std::get<Number>(world.call("Damage", {ada})) == 5, "standalone damage changed");
    const auto first = world.preview("Hit", ada);
    check(first.change.single().field == "Life" && first.change.single().after == Scalar{5}, "wrong destination or calculation");
    check(first.membership.size() == 1 && first.membership.front().selector == "Wounded",
          "compound predicate did not see the projected instance");
    check(get<Number>(fields, "Life") == 10 && world.find("Wounded").empty(), "preview mutated the unit");

    world.apply("Hit", ada);
    check(world.find("Wounded") == std::vector<InstanceId>{ada}, "membership disagreed with preview");
    rejects([&] { world.apply("Risky", ada); }, "test:18: division by zero");
    check(get<Number>(fields, "Life") == 5, "failed expression mutated the unit");

    const auto second = world.preview("Hit", ada);
    check(second.membership.size() == 2, "lost the dependency through an open helper");
    world.apply("Hit", ada);
    check(world.find("Alive").empty() && world.find("Wounded").empty(), "stale helper result");
    rejects([&] { world.apply("Risky", ada); }, "Ada not Alive");

    std::size_t uses = 0;
    for (const auto& use : world.rules().symbols.find("Unit")->expected) {
        if (use.owner == "Wounded" && use.field == "Life") ++uses;
    }
    check(uses == 1, "repeated field read produced duplicate requirements");
}

static void assignments(const UniverseSource& source) {
    World world(compile(parse(R"(:: Unit _
Life : ^Integer
Power : ^Integer
; Ada ^Unit
Life : -5
Power : 8
:: Dead ^Filter
is : ^Unit
where : Life < 0
:: Revive ^Action
target : ^Dead
change : Life = 1
:: Restore ^Action
target : ^Unit
change : Life=Power - 2
:: Reset ^Action
target : ^Unit
change : target.Life = -5
)"), source));

    const InstanceId id{"Ada"};
    const auto& unit = world.instance(id);
    const auto revive = world.preview("Revive", id);
    check(revive.change.single().before == Scalar{-5} && revive.change.single().after == Scalar{1}, "treated assignment as a delta");
    check(revive.membership.size() == 1 && !revive.membership.front().matches, "stale membership");
    check(!unit.changed(), "preview wrote state");

    const auto& rules = world.rules();
    const auto& mutation = rules.clauses.at("Revive").mutations.at(0);
    const auto after = rules.consequences(rules.selection("Revive"), mutation).after;
    check(after && after->lower == 1 && after->upper == 1, "missed a fixed result");
    world.apply("Revive", id);
    check(get<Number>(unit.fields, "Life") == 1 && unit.changed("Life"), "lost the assigned value");
    rejects([&] { world.apply("Revive", id); }, "Ada not Dead");

    world.apply("Restore", id);
    check(get<Number>(unit.fields, "Life") == 6 && !unit.changed("Power"), "wrote the right operand");
    world.apply("Reset", id);
    check(!unit.changed() && world.matches("Dead", id), "assignment lost the opening state");
}

static void late(const UniverseSource& source) {
    World world(compile(parse(R"(:: Eligible ^Filter
is : ^Actor
where : Passing Energy
:: Spend ^Action
target : ^Eligible
change : Energy - (Cost * 2)
)"), source));
    const auto& symbols = world.rules().symbols;
    check(!symbols.find("Actor")->defined(), "invented an actor");
    check(!symbols.find("Passing")->defined(), "invented a predicate helper");
    check(!symbols.find("Cost"), "mistook an implicit field for a global function");
    check(symbols.find("Passing")->expected.back().type == "Boolean", "lost required result");

    world.extend(parse(R"(:: Actor _
Energy : ^Integer
Cost : ^Integer
; unit ^Actor
Energy : 4
Cost : 2
:: Passing -> ^Boolean
n : ^Integer
-> n >= 1
)"));
    world.apply("Spend", {"unit"});
    check(world.find("Eligible").empty(), "loading the subject and helper did not resolve the rule");
}

static void references(const UniverseSource& source) {
    World world(compile(parse(R"(:: Life _
    Minimum : ^Integer
:: ReadyLife ^Life
    Minimum : 10
:: Format _
:: Player _
    Life : ^Integer
    Format : ^Format
:: Ready ^Filter
    is : ^Player
    where : Life == @ReadyLife.Minimum and IsLife @Life and Format == @Practice
:: Spend ^Action
    target : ^Ready
    change : Life - 1
:: IsLife -> ^Boolean
    value : ^Life
    -> value == @Life
:: Global -> ^Life
    -> @Life
)"), source));

    const auto issue = world.rules().symbols.problem("Ready");
    check(issue.find("@Practice [undefined]") != std::string::npos, issue);

    world.extend(parse(R"(:: Practice ^Format
; Ada ^Player
    Life : 10
    Format : @Practice
)"));

    check(std::get<Reference>(world.call("Global")).name == "Life", "shadowed a global outside a rule");
    check(world.matches("Ready", {"Ada"}), "lost a field or unrelated global inside a rule");
    world.apply("Spend", {"Ada"});
    check(!world.matches("Ready", {"Ada"}), "definition followed a write");
}

static void demand(const UniverseSource& source) {
    World world(compile(parse(R"(:: Counter _
Count : ^Integer
:: Nonzero ^Filter
is : ^Counter
where : Count != 0
:: Small ^Filter
is : ^Nonzero
where : 10 / Count >= 2
; empty ^Counter
Count : 0
)"), source));
    check(world.find("Small").empty(), "evaluated a rejected subject's expression");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing project root");
        const std::string file = std::string(argv[1]) + "/universes/strata.strix";
        const UniverseSource source = std::make_shared<strata::Universe>(readFiles({file}));
        for (const auto& policy : {UniverseSource{}, source}) {
            expressions(policy);
            assignments(policy);
            late(policy);
            references(policy);
            demand(policy);
        }
    });
}
