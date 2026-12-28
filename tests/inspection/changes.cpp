// Compare each live value with its own starting value across writes, loads
// and restored state. Inspection must preserve the evidence of an earlier check.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"

using namespace strix;

static void changes() {
    const auto data = parse(R"(:: Item _
    Count : ^Integer
    Note : ^String
:: Stock ^Item
    Count : 10
    Note : "* untouched"
; copy ^Stock
    Count : 4
:: Use ^Action
    target : ^Item
    change : Count - 1
:: Add ^Action
    target : ^Item
    change : Count + 1
:: Same ^Action
    target : ^Item
    change : Count + 0
:: CurrentCount -> ^Integer
    ; item : ^Item
    -> @item.Count
)");
    World world(compile(data));
    const InstanceId id{"copy"};
    const auto generated = world.create("Stock");
    check(!world.instance(id).changed(), "counted an opening override as a write");

    world.preview("Use", id);
    world.apply("Same", id);
    check(!world.instance(id).changed(), "marked a preview or a no-op");

    world.apply("Use", id);
    world.apply("Use", id);
    world.apply("Add", id);
    check(world.instance(id).changed("Count"), "forgot the starting count");
    check(!world.instance(id).changed("Note"), "marked an untouched string");
    check(!world.instance(generated).changed(), "a sibling inherited the marker");

    world.extend(parse("; extra ^Stock"));
    check(world.instance(id).changed("Count"), "load reset a live baseline");
    check(std::get<Number>(world.call("CurrentCount", {id})) == 3, "lost the live value");
    check(!world.instance({"extra"}).changed(), "new record started dirty");

    std::ostringstream out;
    inspect(out, world);
    check(out.str().find("  * Count : 3\n    Note : \"* untouched\"") != std::string::npos,
          "misaligned or missing change marker");
    World restored({compile(data).rules, parse(out.str())});
    check(get<Number>(restored.instance(id).fields, "Count") == 3, "failed to load marked data");
    check(std::get<Number>(restored.call("CurrentCount", {id})) == 3, "lost the imported value");
    check(!restored.instance(id).changed(), "import retained another world's history");

    world.apply("Add", id);
    check(!world.instance(id).changed(), "returning to the overridden value kept the marker");
    world.apply("Use", generated);
    check(world.instance(generated).changed(), "generated copy had no starting value");
    check(std::get<Number>(world.call("CurrentCount", {generated})) == 9, "lost a generated copy’s change");
    world.apply("Add", generated);
    check(!world.instance(generated).changed(), "generated copy lost its baseline");
}

// The same field can have a definition default, a per-copy override and
// a current value. A real field named initial follows the ordinary path.
static void addresses() {
    World world(compile(parse(R"(:: Counter _
    Count : ^Integer
:: Seed ^Counter
    Count : 2
:: Item _
    Count : ^Integer
    initial : ^Counter
:: Stock ^Item
    Count : 10
    initial : @Seed
; copy ^Stock
    Count : 4
:: Use ^Action
    target : ^Item
    change : Count - 1
:: CountOf -> ^Integer
    initial : ^Item
    -> @initial.Count
:: ThroughField -> ^Integer
    ; item : ^Item
    -> item.initial.Count
:: StockCount -> _
    -> @Stock.Count
:: ReadsField ^Filter
    is : ^Item
    where : initial.Count == 2
)")));
    const InstanceId copy{"copy"};
    world.apply("Use", copy);

    check(std::get<Number>(world.call("StockCount")) == 10, "lost the declared default");
    check(std::get<Number>(world.call("CountOf", {Reference{"Stock"}})) == 10, "lost definition argument");
    check(std::get<Number>(world.call("CountOf", {copy})) == 3, "lost instance update");
    check(std::get<Number>(world.call("ThroughField", {copy})) == 2, "reserved a nested field name");
    check(world.matches("ReadsField", copy), "reserved a subject field name");

    const auto inspectOne = [&](const std::string& input) {
        return command(world, {}, input).text;
    };
    check(inspectOne("@Stock.Count") == "    @Stock.Count : 10\n", "wrong definition value");
    check(inspectOne("@copy.Count") == "    @copy.Count : 3\n", "wrong addressed value");
    check(inspectOne("@copy.initial.Count") == "    @copy.initial.Count : 2\n", "lost nested identity");
    check(inspectOne("; copy Count") == "  * Count : 3\n", "wrong live value");
    rejects([&] { inspectOne("; copy initial.Count"); }, "missing field initial.Count on ^Stock");
}

static void evidence(const std::string& root) {
    World world(compile(duelFixture(root)));
    const InstanceId id{"Bea"};
    world.apply("Hit", id);
    const auto decision = world.eligibility("Heal", id);
    check(decision.observed.size() == 1, "captured an unrelated player");
    const auto& steps = decision.lineage();
    check(steps.size() == 4, "missing requirement");
    for (std::size_t i = 1; i < steps.size(); ++i) {
        const auto& owner = steps[i].name;
        check(decision.rules->selector(owner) == steps[i - 1].name, "invented a dependency");
    }

    world.extend(parse(":: Reset ^Action\ntarget : ^Player\nchange : Life + 5"));
    world.apply("Reset", id);
    check(!world.instance(id).changed(), "live state failed to return to 5");
    const auto saved = trace(decision);
    check(saved.text.find("* Life : 0") != std::string::npos, "trace reread a changed instance");
    check(saved.text.find(":: Reset") == std::string::npos, "trace included a later rule");
    check(world.eligibility("Heal", id).accepted(), "old decision contaminated the new check");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing root");
        changes();
        addresses();
        evidence(argv[1]);
    });
}
