// Check that inspection navigates the linked program and reports only evidence
// the live evaluator actually used, including deferred universe policies.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"
#include "inspection/catalog.hpp"
#include "language/universe/universe.hpp"

using namespace strix;
using namespace strix::inspection;

static bool has(const Links& links, Kind kind, const std::string& name) {
    for (const auto& link : links) {
        if (link.target == Target{kind, name}) return true;
    }
    return false;
}

static void duel(const std::string& root) {
    const auto game = duelFixture(root);
    const auto source = readFiles({root + "/universes/strata.strix"});
    World world(compile(game, std::make_shared<strata::Universe>(source)));

    const auto links = related(world, {Kind::symbol, "Heal"});
    const auto path = world.rules().selection("Heal");
    check(has(links, Kind::symbol, path.model), "lost player");
    for (const auto& name : path.filters) check(has(links, Kind::symbol, name), "lost " + name);
    check(has(links, Kind::supplied, "Action"), "missing contract");
    check(!has(links, Kind::instance, "Ada"), "rejected subject offered for Heal");
    check(has(links, Kind::instance, "Bea"), "missing live target");
    check(links.at(1).token == "^Wounded" && links.at(2).token == "^Alive" && links.at(3).token == "^Player",
          "requirements should follow the references from Heal");
    const auto ada = related(world, {Kind::instance, "Ada"});
    check(has(ada, Kind::symbol, "Alive") && has(ada, Kind::symbol, "Hit"), "missing available rules");
    check(!has(ada, Kind::symbol, "Wounded") && !has(ada, Kind::symbol, "Heal"), "offered invalid rules");

    const auto before = world.eligibility("Heal", {"Ada"});
    check(before.rejectedBy == "Wounded" && before.lineage()[1].predicate() == true, "wrong failed condition");
    const auto& reads = before.lineage()[2].reads;
    check(reads.size() == 2, "comparison lost an operand");
    const auto& read = reads.at(0);
    check(read.field == "Life" && std::get<Number>(read.value) == 10, "missing observed value");
    check(reads[1].field == "FullLife" && std::get<Number>(reads[1].value) == 10, "missing declared full Life");
    const auto& where = required(world.rules().declarations.at("Wounded"), "where");
    for (const auto& operand : reads) {
        check(std::get<InstanceId>(operand.subject).name == "Ada", "compared different instances");
        check(operand.at.line == where.at.line, "lost field origin");
    }

    world.apply("Hit", {"Ada"});
    check(has(related(world, {Kind::symbol, "Heal"}), Kind::instance, "Ada"), "missing new target");
    check(has(related(world, {Kind::instance, "Ada"}), Kind::symbol, "Heal"), "missing new action");
    const auto after = world.eligibility("Heal", {"Ada"});
    check(after.rejectedBy.empty(), "eligibility was cached");
    check(std::get<Number>(after.lineage()[2].reads.at(0).value) == 5, "stale evidence");
    check(std::get<Number>(read.value) == 10, "earlier observation was changed");
    check(trace(before).text.find("    Life : 10") != std::string::npos, "re-read Ada after the hit");
    check(trace(after).text.find("  * Life : 5") != std::string::npos, "lost the new state");

    world.apply("Hit", {"Bea"});
    const auto critical = applicable(world, {Kind::instance, "Bea"});
    check(critical.size() == 3 && has(critical, Kind::symbol, "Critical"), "lost Critical at zero Life");
    check(has(critical, Kind::symbol, "Revive"), "lost Revive on a critical player");
    check(has(critical, Kind::symbol, "Hit"), "lost Hit on a critical player");
    check(has(related(world, {Kind::symbol, "Hit"}), Kind::instance, "Bea"), "missed critical subject");
    const auto stopped = world.eligibility("Heal", {"Bea"});
    check(stopped.rejectedBy == "Alive", "lost direct refusal");
    const auto& steps = stopped.lineage();
    using Outcome = Eligibility::Outcome;
    check(steps.size() == 4, "truncated a refusal at the first failure");
    check(steps[0].name == "Player" && steps[0].outcome == Outcome::satisfied, "lost model check");
    check(steps[1].name == "Alive" && steps[1].outcome == Outcome::failed, "lost direct cause");
    check(steps[2].name == "Wounded" && steps[2].outcome == Outcome::blocked, "blamed the child");
    check(steps[3].name == "Heal" && steps[3].outcome == Outcome::blocked, "lost the action");
    check(steps[1].predicate() == false && steps[1].selected == "Critical", "missed selected branch");
    check(steps[1].predicates.at("Critical") && steps[1].reads.size() == 3, "lost a comparison");
    check(!steps[1].predicates.at("Dead"), "skipped or selected Dead at zero");
    check(!steps[2].predicate() && steps[2].reads.empty(), "read a blocked comparison");

    World bare(compile(game, std::make_shared<strata::Universe>()));
    check(has(index(bare, Section::actions), Kind::symbol, "Heal"), "missing native action");
    const auto plain = related(bare, {Kind::symbol, "Heal"});
    check(has(plain, Kind::symbol, "Wounded"), "lost structural reference");
    check(has(plain, Kind::instance, "Bea"), "lost native eligibility");
}

static void openings() {
    World world(compile(parse("; _ ^Future\n; named ^Future", "opening")));
    check(world.openingRequest({"i1"})->at.line == 1, "lost pending origin");
    check(has(index(world, Section::issues), Kind::opening, "i1"), "missing pending link");
    world.extend(parse(":: Future _"));

    check(world.openingRequest({"i1"})->name == "_", "rewrote anonymous request");
    check(world.openingRequest({"named"})->name == "named", "lost named opening");
    check(!world.openingRequest(world.create("Future")), "invented a source location");
    check(index(world, Section::issues).empty(), "stale pending link");
    check(has(related(world, {Kind::symbol, "Future"}), Kind::instance, "i2"), "missing generated copy");
}

static void policies() {
    const auto file = parse(R"(:: Select _
    from : ^Selector
    test : ^Predicate
    keep : @Ignore

:: Ignore -> ^Boolean
    source : ^Boolean
    condition : ^Boolean
    -> source

:: Change _
    subject : ^Selector
    modify : ^Mutation
    allow : @Never

:: Never -> ^Boolean
    source : ^Boolean
    -> false
)");

    const auto game = parse(R"(:: Item _
    Count : ^Integer
; box ^Item
    Count : 5
:: Chosen ^Select
    from : ^Item
    test : Count > 1
:: Drop ^Change
    subject : ^Chosen
    modify : Count - 1
:: Ignore _
)");
    World world(compile(game, std::make_shared<strata::Universe>(file)));
    const auto result = world.eligibility("Drop", {"box"});
    check(result.rejectedBy == "Drop", "missed action veto");
    const auto& chosen = result.lineage().at(1);
    check(!chosen.predicate() && chosen.reads.empty(), "forced lazy test");
    check(command(world, {}, ":relations box").text == "@Chosen from -> @box\n",
          "lost the supplied relation or reported a vetoed update");
    const auto live = applicable(world, {Kind::instance, "box"});
    check(has(live, Kind::symbol, "Chosen"), "ignored policy membership");
    check(!has(live, Kind::symbol, "Drop"), "vetoed action offered on the instance");
    check(applicable(world, {Kind::symbol, "Drop"}).empty(), "vetoed action had a target");

    const auto report = trace(result);
    check(report.text.find("subject : ^Chosen") != std::string::npos, "lost the target key");
    check(report.text.find("from : ^Item") != std::string::npos, "lost the source key");
    check(report.text.find(":: Never -> ^Boolean") != std::string::npos, "missing veto function");

    std::istringstream lines(report.text);
    std::map<std::string, Emphasis> marks;
    std::string line;
    int index = 0;
    while (std::getline(lines, line)) {
        const auto key = line.find_first_not_of(' ');
        if (key != std::string::npos) marks[line.substr(key)] = report.emphasis(index);
        ++index;
    }
    check(marks.at("test : Count > 1") == Emphasis::skipped, "forced lazy predicate");
    check(marks.at("allow : @Never") == Emphasis::failure, "hidden policy refusal");
    check(has(related(world, {Kind::supplied, "Select"}), Kind::supplied, "Ignore"), "lost scoped policy");
    check(related(world, {Kind::symbol, "Ignore"}).empty(), "shadowing leaked policy references");
}

static void reads() {
    World world(compile(parse(R"(:: Unit _
    Life : ^Integer
    Secret : ^Integer
; a ^Unit
    Life : 1
    Secret : 17
:: Survives -> ^Boolean
    piece : ^Unit
    -> piece.Life > 0 or piece.Secret > 0
:: Eligible ^Filter
    is : ^Unit
    where : Survives is
)")));

    const auto result = world.eligibility("Eligible", {"a"});
    const auto& values = result.lineage().at(1).reads;
    check(values.size() == 1 && values.front().field == "Life", "read a skipped operand or lost a call");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        duel(argv[1]);
        openings();
        policies();
        reads();
    });
}
