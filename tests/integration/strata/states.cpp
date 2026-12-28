// Naming a decision or reordering its outcomes must preserve Discovery,
// selection, traces and admission for exactly the same subjects.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"
#include "language/universe/universe.hpp"

using namespace strix;
using Coverage = strata::Branches::Coverage;

static const strata::Branches& group(const World& world, const std::string& state) {
    const auto& rules = world.rules();
    return rules.branches.at(rules.symbols.origin(state));
}

static void order(const UniverseSource& universe, const std::string& header, const std::string& states) {
    const std::string code = R"(:: Hit ^Action
target : ^Alive | ^Critical
change : Life - 5
:: Vulnerable ^Filter
is : ^Critical|^Alive
where : Life <= 5
:: Player _
Life : ^Integer
:: Other _
; stone ^Other
; Bea ^Player
Life : 5
)";
    World world(compile(parse(code + header + "\nis : ^Player\n" + states), universe));
    const InstanceId id{"Bea"};
    const auto& rules = world.rules();
    check(group(world, "Dead").coverage == Coverage::complete, "unproved boundary");
    check(&rules.declaration("Critical") == &rules.declaration("Dead"), "duplicated source");
    check(!rules.symbols.find("_"), "published the anonymous slot");
    check(world.find("Hit") == std::vector<InstanceId>{id}, "included an unrelated instance");
    if (rules.peerGroup("Vitality")) {
        check(!rules.hasClause("Vitality"), "invented a fourth outcome");
        check(world.state("Vitality", {"stone"}).empty(), "classified an unrelated instance");
    }

    for (const auto* state : {"Alive", "Critical"}) {
        check(world.matches("Vulnerable", id), "missed alternative source");
        const auto hit = world.eligibility("Hit", id);
        check(hit.accepted(), "missed alternative target");
        const auto& sources = hit.lineage().back().sources;
        check(sources.size() == 1, "duplicated shared decision");
        const auto& result = sources.front().back();
        check(result.predicates.size() == 3 && result.selected == state, "ordered the tests");
        if (rules.peerGroup("Vitality")) {
            check(world.state("Vitality", id) == result.selected, "property disagrees with selection");
        }
        const auto report = trace(hit).text;
        const auto source = report.find(header);
        check(source != std::string::npos && source == report.rfind(header), "missing or duplicate source");
        check(report.find("target : ^Alive | ^Critical") != std::string::npos, "lost target list");
        world.apply("Hit", id);
    }

    check(get<Number>(world.instance(id).fields, "Life") == -5, "applied Hit twice");
    check(world.matches("Dead", id) && !world.matches("Vulnerable", id), "missed Dead");
    rejects([&] { world.apply("Hit", id); }, "Bea not (^Alive | ^Critical)");
    check(!world.matches("Dead", {"stone"}), "included the wrong model");

    world.extend(parse("; Cy ^Player\nLife : 0"));
    check(world.find("Hit") == std::vector<InstanceId>{{"Cy"}}, "load lost the group");
}

static void discovery(const std::string& header) {
    const std::string start = ":: Player _\nLife : ^Integer\n" + header + "\nis : ^Player\n";
    World conflict(compile(parse(start + "Alive : Life >= 0\nCritical : Life == 0\nDead : else")));
    check(group(conflict, "Alive").coverage == Coverage::invalid, "overlap resolved by priority");
    for (const auto* name : {"Alive", "Critical", "Dead"}) {
        const auto why = conflict.rules().symbols.problem(name);
        check(why.find("overlap ^Alive ^Critical at Life : 0") != std::string::npos, "no witness");
    }

    World gap(compile(parse(start + "Dead : Life < 0\nAlive : 0 < Life")));
    check(gap.rules().symbols.problem("Alive").find("gap at Life : 0") != std::string::npos, "missing gap");
    check(gap.instances().empty(), "needed a sample instance");

    World fallback(compile(parse(start + R"(Critical : else
Dead : Life < 0
Alive : Life > 0
; Ada ^Player
Life : 0
; Bea ^Player
Life : 8)")));
    check(fallback.matches("Critical", {"Ada"}), "no fallback");
    check(fallback.matches("Alive", {"Bea"}), "fallback took precedence");

    rejects([&] { compile(parse(start + "Alive : else\nDead : else")); }, "test:6: duplicate else after Alive");
    rejects([&] { compile(parse(start + "Alive : true\nAlive : false")); }, "test:6: duplicate definition Alive");
}

static void live(const UniverseSource& universe, const std::string& header) {
    const std::string code = R"(:: Player _
Life : ^Integer
Limit : ^Integer
; Ada ^Player
Life : 5
Limit : 0
:: Hit ^Action
target : ^Player
change : Life - 5
)";
    for (const bool overlap : {false, true}) {
        const auto states = overlap ? "Up : Life >= Limit\nDown : Life <= Limit" :
                                      "Up : Life > Limit\nDown : Life < Limit";
        World world(compile(parse(code + header + "\nis : ^Player\n" + states), universe));
        check(group(world, "Up").coverage == Coverage::unknown, "invented a static proof");
        const auto error = overlap ? "test:10: overlap ^Up ^Down for ; Ada" : "test:10: gap for ; Ada";
        rejects([&] { world.preview("Hit", {"Ada"}); }, error);
        rejects([&] { world.apply("Hit", {"Ada"}); }, error);
        check(!world.instance({"Ada"}).changed(), "invalid projection changed the player");
    }
}

static void lists() {
    World world(compile(parse(R"(:: Unit _
Life : ^Integer
; Ada ^Unit
Life : 5
:: Positive ^Filter
is : ^Unit
where : Life > 0
:: Hit ^Action
target : ^Small | ^Positive
change : Life - 1)")));
    rejects([&] { world.find("Hit"); }, "Hit.target -> ^Small [undefined]");
    world.extend(parse(":: Small ^Filter\nis : ^Unit\nwhere : Life < 10"));
    check(world.find("Hit").size() == 1, "duplicated target");
    world.apply("Hit", {"Ada"});
    check(get<Number>(world.instance({"Ada"}).fields, "Life") == 4, "two matching filters applied twice");

    rejects([] { compile(parse(":: A _\n:: B _\n:: F ^Filter\nis : ^A | ^B\nwhere : true")); },
            "test:4: different subjects in ^A | ^B");
    rejects([] { compile(parse(":: F ^Filter\nis : ^A | B\nwhere : true")); }, "test:2: expected ^Name");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        const auto code = readFiles({std::string(argv[1]) + "/universes/strata.strix"});
        const UniverseSource authored = std::make_shared<strata::Universe>(code);
        for (const auto* header : {":: _ ^Filter", ":: Vitality ^Filter"}) {
            for (const auto& source : {UniverseSource{}, authored}) {
                order(source, header, "Alive : Life > 0\nCritical : Life == 0\nDead : Life < 0");
                order(source, header, "Dead : Life < 0\nCritical : Life == 0\nAlive : Life > 0");
                live(source, header);
            }
            discovery(header);
        }
        lists();
    });
}
