// Keep the initial duel contract and verify live identity, replayable state text,
// isolation across worlds and checked refusal at both load and execution.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"

using namespace strix;
using Ids = std::vector<InstanceId>;

static void duel(const std::string& root) {
    const auto program = compile(duelFixture(root));
    World world(program);
    check(world.find("Wounded") == Ids{{"Bea"}}, "starting state");
    rejects([&] { world.apply("Heal", {"Ada"}); }, "Ada not Wounded");

    world.apply("Hit", {"Ada"});
    check(world.find("Wounded") == Ids{{"Ada"}, {"Bea"}}, "live membership");

    world.apply("Heal", {"Ada"});
    world.apply("Hit", {"Bea"});
    check(world.find("Wounded").empty(), "inherited condition");
    check(world.find("Alive") == Ids{{"Ada"}}, "alive");
    check(world.find("Player") == Ids{{"Ada"}, {"Bea"}}, "stable identities");

    rejects([&] { world.apply("Heal", {"Bea"}); }, "Bea not Wounded <- not Alive");
    check(get<Number>(world.instance({"Bea"}).fields, "Life") == 0, "refusal changed life");
    check(World(program).find("Wounded") == Ids{{"Bea"}}, "reopening mutated data");
}

static void lineage(const std::string& root) {
    World world(compile(duelFixture(root)));
    world.extend(parse(R"(:: LowLife ^Filter
    is : ^Wounded
    where : Life < 4
:: Urgent ^Filter
    is : ^LowLife
    where : Life + 2147483647 > 0
:: Rescue ^Action
    target : ^Urgent
    change : Life + 1
)"));

    // At 10 Life the second filter decides. Running Urgent would overflow.
    try {
        world.apply("Rescue", {"Ada"});
        check(false, "admitted a blocked action");
    } catch (const Refusal& refusal) {
        const auto& result = refusal.decision;
        check(result.subject.name == "Ada" && result.rejectedBy == "Wounded", "wrong cause");
        check(result.reason() == "Ada not Urgent <- not LowLife <- not Wounded", "wrong causal chain");
        const auto& steps = result.lineage();
        check(steps.size() == 6 && steps.back().name == "Rescue", "truncated a deep path");
        check(steps[2].outcome == Eligibility::Outcome::failed, "lost the first refusal");
        for (std::size_t i = 3; i < steps.size(); ++i) {
            check(steps[i].outcome == Eligibility::Outcome::blocked, "missed a transitive consequence");
            check(!steps[i].predicate() && steps[i].reads.empty(), "ran a blocked requirement");
        }
    }
}

static void identities() {
    const auto program = compile(parse(R"(; _ ^Red
; i1 ^Red
    Count : 0
:: Add ^Action
    target : ^Box
    change : Count + 1
:: Full ^Filter
    is : ^Box
    where : Count == 2147483647
:: Red ^Box
    Count : 2147483647
:: Blue ^Box
    Count : 2147483647
:: Box _
    Count : ^Integer
)"));
    World world(program);
    check(world.find("Full") == Ids{{"i2"}}, "anonymous ID collision");
    check(world.find("Blue").empty(), "matched by shape instead of identity");
    rejects([&] { world.apply("Add", {"i2"}); }, "integer overflow on Count");
    check(world.find("Full") == Ids{{"i2"}}, "overflow changed count");

    rejects([&] { world.create("Box"); }, "<create>: missing Count on Box");
    const auto id = world.create("Red");
    check(id.name == "i3", "failed request consumed an ID");
    check(world.find("Red").size() == 3, "named, anonymous and generated");

    world.apply("Add", {"i1"});
    std::ostringstream output;
    inspect(output, world);

    const World restored({program.rules, parse(output.str())});
    check(restored.find("Full") == world.find("Full"), "state projection lost identities");
    check(get<Number>(restored.instance({"i1"}).fields, "Count") == 1, "state projection lost change");
}

static void inspectable() {
    const auto program = compile(parse(R"(:: Item _
    Description : ^String
    Related :
        ^Item : ^Integer
:: Copy ^Item
    Description : "A \"name\""
    Related :
        @Copy : 3
:: View ^Filter
    is : ^Other
    where : Count > 0
:: Other _
    Count : ^Integer
)", "catalog"));

    World world(program);
    const auto request = parse("; Copy ^Copy").front();
    world.instantiate(request);
    check(world.find("View").empty(), "read a field from an unrelated subject");

    std::ostringstream rule;
    inspect(rule, world.rules(), "View");
    check(rule.str() == "# catalog:9\n:: View ^Filter\n    is : ^Other\n    where : Count > 0\n",
          "lost authored rule or source");

    std::ostringstream output;
    inspect(output, world, {"Copy"});
    const World restored({program.rules, parse(output.str())});
    const auto& data = restored.instance({"Copy"}).fields;
    check(get<std::string>(data, "Description") == "A \"name\"", "changed escaped text");
    check(std::get<Number>(get<Table>(data, "Related").at({"Copy"})) == 3, "lost reference table");
}

static void bad(const std::string& source, const std::string& reason) {
    rejects([&] { World world(compile(parse(source))); }, "test:" + reason);
}

static void diagnostics() {
    bad(":: Action _", "1: reserved role Action");
    bad(":: Box Blue", "1: expected ^Name (use ; id ^Type for a live instance)");
    bad(":: Box _\n    Count : ^Integer\n; Blue ^Box\n    Cost : 4", "4: unknown field Cost");
    bad(":: Box _\n    Count : ^Integer\n; Blue ^Box", "3: missing Count on Blue");
    bad(":: Box _\n; x ^Box\n; x ^Box", "3: duplicate instance x");
    bad(":: Box _\n:: Box _", "2: duplicate definition Box, first at test:1");
    bad(":: Case ^Filter\n    is : ^Case\n    where : x < 0", "2: cyclic Filter ^Case");
    bad(":: Alias ^Filter\n    is : ^Unknown\n    where : x = 0", "3: unexpected token =");
    bad(":: Test -> ^Integer\nn : ^Integer\n-> n = 5", "3: unexpected token =");
    bad(":: Bad ^Action\ntarget : ^Unit\nchange : Life = Power = 1", "3: unexpected token =");
    bad(":: Bad ^Action\ntarget : ^Unit\nchange : Life == 1",
        "3: expected field = value, field + amount or field - amount");
    bad(":: Bad ^Action\ntarget : ^Unit\nchange : Owner.Life = 1",
        "3: expected field = value, field + amount or field - amount");
    bad(":: Add ^Action\n    target : ^Unknown\n    change : x + 2147483648",
        "3: expected a 32-bit integer, got '2147483648'");
    bad(":: Add ^Action\n    target : ^Unknown\n    change : (x + y) - 1",
        "3: expected field = value, field + amount or field - amount");
}

static void incomplete() {
    World names(compile(parse(":: Item _\n    Parent : ^Item\n; root ^Item\n    Parent : @root")));
    check(names.instances().empty(), "a live ID satisfied a definition reference");
    rejects([&] { names.instance({"root"}); }, "; root.Parent -> @root [undefined]");

    World chained(compile(parse(":: A ^Filter\n    is : ^B\n    where : x < 0\n"
                                ":: B ^Filter\n    is : ^Missing\n    where : x > 0")));
    rejects([&] { chained.find("A"); }, "A.is -> ^B.is -> ^Missing [undefined]");
    const auto* missing = chained.rules().symbols.find("Missing");
    check(missing->users.front().at.location() == "test:5", "lost origin of unknown selector");

    World incompatible(compile(parse(R"(:: Box _
    Name : ^String
:: Call ^Action
    target : ^Box
    change : Name + 1
:: Cold ^Filter
    is : ^Box
    where : Name < 2
; x ^Box
    Name : "Red"
:: Reset ^Action
    target : ^Box
    change : Name = 1
:: Missing ^Action
    target : ^Box
    change : Life = 1
)")));
    rejects([&] { incompatible.apply("Call", {"x"}); }, "Call needs Box.Name : ^Integer [incompatible] at test:5");
    rejects([&] { incompatible.find("Cold"); }, "Cold needs Box.Name : ^Integer [incompatible] at test:8");
    rejects([&] { incompatible.apply("Reset", {"x"}); }, "Reset needs Box.Name : ^Integer [incompatible] at test:13");
    rejects([&] { incompatible.preview("Missing", {"x"}); }, "Missing needs Box.Life : ^Integer [missing] at test:16");
    check(get<std::string>(incompatible.instance({"x"}).fields, "Name") == "Red", "mutated incompatible field");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing project root");
        duel(argv[1]);
        lineage(argv[1]);
        identities();
        inspectable();
        diagnostics();
        incomplete();
    });
}
