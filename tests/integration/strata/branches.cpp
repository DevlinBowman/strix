// A named branch can be queried and targeted on its own. All names share
// the same source check, and a failed source never takes the fallback.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"
#include "language/universe/universe.hpp"
#include "runtime/selection/selection.hpp"

using namespace strix;

static void binary(const UniverseSource& source) {
    World world(compile(parse(R"(:: Player _
Life : ^Integer
:: Card _
; card ^Card
; ada ^Player
Life : 0
:: Revive ^Action
target : ^Dead
change : Life + 1
:: Alive ^Filter
is : ^Player
where : Life > 0
else : Dead
:: Inactive ^Filter
is : ^Player
where : ^Dead
)"), source));
    const InstanceId id{"ada"};
    check(world.find("Alive").empty(), "wrong initial outcome");
    check(world.find("Dead") == std::vector<InstanceId>{id}, "fallback included a non-player");
    check(world.matches("Inactive", id) && world.matches("Revive", id), "unusable named outcome");
    check(!world.rules().declarations.count("Dead"), "invented another declaration");
    check(&world.rules().declaration("Dead") == &world.rules().declaration("Alive"), "copied declaration");

    const auto& rules = world.rules();
    int lookups = 0;
    const auto lookup = [&](const InstanceId& subject) -> const Instance& {
        ++lookups;
        return world.instance(subject);
    };
    const Evaluation context{rules.functions, rules.catalog, rules.symbols, lookup};
    strata::SelectionRun run{rules, id, context};
    check(run.rejectedBy(rules.selection("Alive")) == "Alive", "incorrect first branch");
    const int initial = lookups;
    check(run.rejectedBy(rules.selection("Dead")).empty(), "missed shared fallback");
    check(initial > 0 && lookups == initial, "re-evaluated the player for the second outcome");

    const auto before = world.eligibility("Dead", id);
    const auto projected = world.preview("Revive", id);
    check(projected.membership.size() == 3, "lost an outcome or its dependent filter");
    check(world.matches("Dead", id), "preview changed membership");
    world.apply("Revive", id);
    check(world.matches("Alive", id) && !world.matches("Dead", id), "both outcomes remained possible");
    check(!world.matches("Inactive", id), "stale dependent filter");
    check(before.lineage().back().selected == "Dead", "changed an earlier decision");
    const auto report = trace(before).text;
    check(report.find("else : Dead") != std::string::npos, "missing branch");
    check(report.find(":: Dead") == std::string::npos, "invented source");
    world.extend(parse("; bea ^Player\nLife : -1"));
    check(world.find("Dead") == std::vector<InstanceId>{{"bea"}}, "load lost a named outcome");
}

static void ordered() {
    World world(compile(parse(R"(:: Unit _
    Life : ^Integer
    Ready : ^Boolean
; unit ^Unit
    Life : 0
    Ready : false
:: Alive ^Filter
    is : ^Unit
    where : Life > 0
    else : Critical
    where : Ready
    else : Dead
:: Awake ^Filter
    is : ^Alive
    where : 10 / Life > 0
    else : Asleep
:: Wake ^Action
    target : ^Dead
    change : Life + 1
:: First ^Filter
    is : ^Unit
    where : true
    else : Second
    where : 10 / Life > 0
    else : Third
)")));
    const InstanceId id{"unit"};
    check(!world.matches("Asleep", id), "fallback escaped a rejected parent");
    check(!world.matches("Second", id) && world.matches("First", id), "forced later condition");
    const auto before = world.eligibility("First", id);
    check(before.lineage().back().predicates.size() == 1, "evaluated after selecting a branch");
    world.apply("Wake", id);
    check(world.matches("Awake", id), "failed to enter child filter");
    check(!world.matches("Asleep", id), "entered both outcomes");
    check(!world.matches("Dead", id) && !world.matches("Critical", id), "entered two states");
}

static void invalid() {
    rejects([] { compile(parse(":: X ^Filter\nis : ^Item\nwhere : true\nelse : X")); },
            "test:4: duplicate definition X");
    rejects([] { compile(parse(":: X ^Filter\nis : ^Item\nwhere : true\nelse : Y\nwhere : false")); },
            "test:5: missing final else on X");
    rejects([] { compile(parse(":: X ^Filter\nis : ^Item\nwhere : true\nelse : ^Y")); },
            "test:4: expected a name after else");
    World incomplete(compile(parse(":: X ^Filter\nis : ^Item\nwhere : not ^Missing\nelse : Y\n:: Item _")));
    check(!incomplete.rules().symbols.find("Y")->ready(), "missing predicate chose a fallback");
}

static void policy(const std::string& root) {
    const auto code = readFiles({root + "/tests/fixtures/inventory/universe.strix"});
    const auto source = std::make_shared<strata::Universe>(code);
    World world(compile(parse(R"(:: Item _
Count : ^Integer
; empty ^Item
Count : 0
; pen ^Item
Count : 2
; ink ^Item
Count : 6
:: Stocked ^Collection
is : ^Item
where : Count > 0
:: Low ^Exclusion
from : ^Stocked
unless : Count >= 3
else : Plenty
)"), source));
    check(world.find("Low") == std::vector<InstanceId>{{"pen"}}, "bypassed the universe policy");
    check(world.find("Plenty") == std::vector<InstanceId>{{"ink"}}, "fallback ignored the source or policy");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        const auto code = readFiles({std::string(argv[1]) + "/universes/strata.strix"});
        binary({});
        binary(std::make_shared<strata::Universe>(code));
        ordered();
        invalid();
        policy(argv[1]);
    });
}
