// Follow one source from structural references through Strata's guarantees
// to a specific subject. Inspection and target queries must never run a write.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "cli/cli.hpp"
#include "application/session/commands.hpp"
#include "language/universe/universe.hpp"

using namespace strix;

static std::string view(const World& world, const std::string& name, const std::string& id = {}) {
    std::ostringstream out;
    if (id.empty()) inspect(out, world.rules(), name);
    else inspect(out, world, name, {id});
    return out.str();
}

static void nativeContracts(const std::string& root) {
    auto players = root + "/tests/fixtures/duel/players.strix";
    auto rules = root + "/tests/fixtures/duel/duel.strix";
    char program[] = "strix";
    char flag[] = "--no-universe";
    char* args[] = {program, flag, players.data(), rules.data()};
    World world(loadGame(4, args));

    check(world.rules().roles().size() == 3 && world.rules().roles().count("Invariant"), "unexpected native contracts");
    check(!world.rules().symbols.find("Loss"), "Strata policy leaked into bare program");
    check(view(world, "Filter").find("where : ^Predicate") != std::string::npos, "missing native Filter");
    check(view(world, "Action").find("change : ^Mutation") != std::string::npos, "missing native Action");
    check(view(world, "Heal").find("where : Life < FullLife") != std::string::npos, "missing requirement");
    check(world.find("Heal") == InstanceList{{"Bea"}}, "wrong native targets");
    const auto change = world.preview("Heal", {"Bea"}).change;
    check(change.single().before == Scalar{5} && change.single().after == Scalar{10}, "wrong native preview");
    command(world, {}, "^Wounded >> Heal");
    check(world.find("Wounded").empty(), "native action did not run");

    world.extend(parse(":: Hurt ^Action\ntarget : ^Alive\nchange : Life - 1"));
    world.apply("Hurt", {"Ada"});
    check(world.find("Wounded") == InstanceList{{"Ada"}}, "load lost native semantics");
}

static void duel(const Document& game, const UniverseSource& universe) {
    Document definitions;
    for (const auto& item : game) {
        if (!item.instance) definitions.push_back(item);
    }

    World design(compile(definitions, universe));
    const auto& rules = design.rules();
    const auto path = rules.selection("Heal");
    check(path.model == "Player" && path.filters == std::vector<std::string>{"Alive", "Wounded"},
          "missing or reversed subject path");
    const auto report = view(design, "Heal");
    check(report.find("Alive : Life > 0") != std::string::npos, "missing inherited condition");
    check(report.find("where : Life < FullLife") != std::string::npos, "missing immediate condition");
    check(report.find("Before :") == std::string::npos, "inferred one maximum for all players");
    check(report.find("Wounded\n            Heal") != std::string::npos, "missing field dependency");
    check(view(design, "Wounded").find("Refines") != std::string::npos, "missing refinement");

    // A literal comparison still supports a universal range without any live subjects.
    design.extend(parse(R"(:: BelowTen ^Filter
    is : ^Alive
    where : Life < 10
:: Boost ^Action
    target : ^BelowTen
    change : Life + 5
)"));
    const auto fixed = view(design, "Boost");
    check(fixed.find("Before : 1 .. 9") != std::string::npos, "missing input bounds");
    check(fixed.find("After : 6 .. 14") != std::string::npos, "assumed a cap");
    check(fixed.find("Preserves\n        ^Alive") != std::string::npos, "lost guaranteed membership");
    check(fixed.find("Hit") == std::string::npos, "known survival could still disable Hit");

    World world(compile(game, universe));
    check(view(world, "Heal") == report, "live records changed the design");
    check(world.find("Heal") == std::vector<InstanceId>{{"Bea"}}, "incorrect initial targets");
    check(world.eligibility("Heal", {"Ada"}).rejectedBy == "Wounded", "wrong refusal");

    world.apply("Hit", {"Bea"});
    const auto critical = view(world, "Heal", "Bea");
    check(critical.find(":: Vitality ^Filter") != std::string::npos, "lost inherited refusal");
    check(critical.find("target : ^Wounded") != std::string::npos, "lost the dependent filter");
    check(critical.find("where : Life < FullLife") != std::string::npos, "lost the skipped comparison");
    const auto decision = world.eligibility("Heal", {"Bea"});
    check(!decision.lineage().at(2).predicate(), "evaluated a skipped comparison");
    check(world.find("Heal").empty(), "zero life qualified");
    rejects([&] { world.apply("Heal", {"Bea"}); }, "Bea not Wounded <- not Alive");

    world.extend(parse("; Cy ^Player\nName : \"Cy\"\nLife : 8\nFullLife : 10\nWard : 0"));
    check(world.find("Heal") == std::vector<InstanceId>{{"Cy"}}, "missed new eligible instance");
    const auto forecast = world.preview("Heal", {"Cy"});
    check(forecast.change.single().after == Scalar{13} && forecast.membership.size() == 1, "bad projection");
    check(get<Number>(world.instance({"Cy"}).fields, "Life") == 8, "inspection changed state");
    world.apply("Heal", {"Cy"});
    check(get<Number>(world.instance({"Cy"}).fields, "Life") == 13, "inferred a maximum of ten");
    check(world.find("Heal").empty(), "target membership did not update");
}

static void depots(const Document& source, const UniverseSource& universe) {
    World world(compile(source, universe));
    check(world.find("Route") == std::vector<InstanceId>{{"ReceivingDepot"}}, "incorrect choices");
    check(world.eligibility("Route", {"FullDepot"}).rejectedBy == "HasRoom", "wrong source check");
    check(world.eligibility("Route", {"RestrictedDepot"}).rejectedBy == "Open", "wrong permission check");
    rejects([&] { world.apply("Route", {"RestrictedDepot"}); }, "RestrictedDepot not Open");
    check(view(world, "Route").find("Open\n            Route") != std::string::npos,
          "missed an inherited dependency on Spaces");
    const auto preview = world.preview("Route", {"ReceivingDepot"});
    check(preview.membership.size() == 2, "a change to the parent did not reach the child");
    check(preview.membership.back().actions == std::vector<std::string>{"Route"}, "wrong action");
    world.apply("Route", {"ReceivingDepot"});
    check(world.find("Route").empty(), "reservation did not consume the last space");
}

static void incomplete() {
    World world(compile(parse(R"(:: Move ^Action
target : ^Ready
change : Count - 1
:: Ready ^Filter
is : ^Item
where : Count > 0
)")));
    check(view(world, "Move").find("Requires") == std::string::npos, "asserted incomplete evidence");
    rejects([&] { world.find("Move"); }, "Move.target -> ^Ready.is -> ^Item [undefined]");

    world.extend(parse(":: Item _\nCount : ^Integer\n; a ^Item\nCount : 2"));
    check(view(world, "Move").find("Requires") != std::string::npos, "did not relink requirements");
    check(world.find("Move") == std::vector<InstanceId>{{"a"}}, "did not relink targets");
}

static void conservative() {
    World world(compile(parse(R"(:: Item _
Count : ^Integer
:: Special ^Item
:: Other _
Count : ^Integer
:: Positive ^Filter
is : ^Item
where : Count > 0 and Count != 5
:: Low ^Filter
is : ^Positive
where : Count <= 5
:: Add ^Action
target : ^Low
change : Count + 1
:: High ^Filter
is : ^Special
where : Count >= 5
:: Unrelated ^Filter
is : ^Other
where : Count >= 5
:: Impossible ^Filter
is : ^Low
where : Count > 5
:: Bad ^Action
target : ^Impossible
change : Count + 2
; box ^Special
Count : 4
)")));
    const auto report = view(world, "Add");
    check(report.find("Preserves") == std::string::npos, "treated partial evidence as a proof");
    check(report.find("High") != std::string::npos, "missed a descendant's dependency");
    check(report.find("Unrelated") == std::string::npos, "followed an unrelated same-named field");
    check(view(world, "Bad").find("No eligible value") != std::string::npos, "missed contradiction");
    check(world.find("Bad").empty(), "contradictory selection matched");
    world.apply("Add", {"box"});
    check(world.find("Positive").empty(), "ignored the unsupported comparison");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing project root");
        const std::string root = argv[1];
        nativeContracts(root);
        incomplete();
        conservative();

        const auto source = readFiles({root + "/universes/strata.strix"});
        const UniverseSource authored = std::make_shared<strata::Universe>(source);
        for (const auto& universe : {UniverseSource{}, authored}) {
            duel(duelFixture(root), universe);
            depots(readFiles({root + "/tests/fixtures/depots.strix"}), universe);
        }
    });
}
