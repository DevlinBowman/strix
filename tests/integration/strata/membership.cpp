// Follow a referenced selector on the same live or projected subject.
// A missing test must block the owner even when the expression negates it.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"
#include "language/universe/universe.hpp"

using namespace strix;

static void membership(const UniverseSource& source) {
    World world(compile(parse(R"(:: Player _
    Life : ^Integer
    Alive : ^Boolean
; ada ^Player
    Life : 5
    Alive : false
:: Other _
; unrelated ^Other
:: Dead ^Filter
    is : ^Player
    where : not ^Alive
:: FlagOff ^Filter
    is : ^Player
    where : not Alive
:: Restore ^Action
    target : ^Dead
    change : Life + 1
)"), source));
    const InstanceId id{"ada"};
    rejects([&] { world.find("Dead"); }, "Dead.where -> ^Alive [undefined]");
    check(world.matches("FlagOff", id), "bare word stopped being a field");

    // A different threshold must govern both selectors without editing Dead.
    world.extend(parse(R"(:: Alive ^Filter
    is : ^Player
    where : Life > 5
:: Repeated ^Filter
    is : ^Player
    where : ^Alive or not ^Alive
)"));
    check(world.find("Dead") == std::vector<InstanceId>{id}, "complement escaped its source");
    check(world.matches("Repeated", id), "could not combine membership with ordinary Boolean operators");
    const auto repeated = world.eligibility("Repeated", id);
    check(repeated.lineage().back().tests.size() == 1, "asked the same test twice");

    const auto decision = world.eligibility("Dead", id);
    const auto& test = decision.lineage().back().tests.at(0).back();
    check(test.name == "Alive" && test.predicate() == false, "lost the negated result");
    check(test.reads.at(0).field == "Life", "lost the actual field read");

    std::ostringstream uses;
    inspect(uses, world.rules(), "Alive");
    check(uses.str().find("where : not ^Alive") != std::string::npos, "discovery inverted the use");
    const auto change = world.preview("Restore", id);
    check(change.membership.size() == 2, "missed an indirect membership change");
    check(world.matches("Dead", id), "preview mutated the player");

    world.apply("Restore", id);
    check(world.matches("Alive", id) && !world.matches("Dead", id), "did not follow the referenced selector");
    check(world.matches("FlagOff", id), "a filter shadowed a field");
    const auto saved = trace(decision).text;
    check(saved.find("    :: Alive ^Filter") != std::string::npos, "missing nested trace");
    check(saved.find("Life : 5") != std::string::npos, "trace reread current state");
}

static void demand() {
    World world(compile(parse(R"(:: Item _
    Count : ^Integer
; empty ^Item
    Count : 0
:: Risk ^Filter
    is : ^Item
    where : 1 / Count > 0
:: Safe ^Filter
    is : ^Item
    where : Count == 0 or ^Risk
:: Left ^Filter
    is : ^Item
    where : not ^Right
:: Right ^Filter
    is : ^Left
    where : true
)")));
    const auto decision = world.eligibility("Safe", {"empty"});
    check(decision.accepted() && decision.lineage().back().tests.empty(), "forced a skipped reference");
    check(trace(decision).text.find(":: Risk") == std::string::npos, "invented a nested evaluation");
    check(world.rules().symbols.problem("Left").find("cyclic") != std::string::npos, "unbounded cycle");
    check(!world.rules().symbols.find("Right")->ready(), "cycle did not block its dependents");

    rejects([] { compile(parse(R"(:: Item _
:: Bad ^Filter
is : ^Item
where : ^Write
:: Write ^Action
target : ^Item
change : Count + 1)")); }, "test:4: expected a selector, got ^Write");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        const auto code = readFiles({std::string(argv[1]) + "/universes/strata.strix"});
        membership({});
        membership(std::make_shared<strata::Universe>(code));
        demand();
    });
}
