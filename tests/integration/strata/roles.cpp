// Exercise each decision through its declaring role. The inventory universe
// uses two selection policies and shares no role names with the duel.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "language/universe/universe.hpp"

using namespace strix;

static void discovery(const Rulebook& rules) {
    std::ostringstream out;
    inspect(out, rules, "Predicate");
    check(out.str().find("Take\n            subject\n                Stocked") != std::string::npos,
          "missing path through collection");
    check(out.str().find("Refill\n            subject\n                Low") != std::string::npos,
          "missing path through exclusion");

    const auto& symbols = rules.universe->module().symbols;
    const auto paths = symbols.traces("Excludes", &rules.symbols);
    check(paths.size() == 1 && paths.front().size() == 3, "wrong cross-scope paths");
    const auto& path = paths.front();
    check(path[0].owner == "Refill" && path[1].owner == "Low", "lost operation or selector");
    check(path[2].owner == "Exclusion" && path[2].site == "keeps", "lost universe binding");
}

static void inventory(const Document& universe, const Document& stock) {
    const auto source = std::make_shared<strata::Universe>(universe);
    World world(compile(stock, source));
    const auto& rules = world.rules();
    check(rules.roles().count("Filter") && rules.roles().count("Action"), "missing native roles");

    World custom(compile(stock, source));
    custom.extend(parse(R"(:: CountLow -> ^Integer
    ; item : ^Low
    -> item.Count
:: NeedsLow ^Exclusion
    from : ^Item
    unless : CountLow from > 5
)"));
    check(custom.find("NeedsLow") == std::vector<InstanceId>{{"pen"}},
          "custom policy inverted a failed live requirement");

    discovery(rules);
    check(world.find("Low") == std::vector<InstanceId>{{"pen"}}, "incorrect exclusion");
    rejects([&] { world.apply("Refill", {"ink"}); }, "ink not Low");

    std::ostringstream out;
    inspect(out, rules, "Exclusion");
    inspect(out, rules, "Adjustment");
    preview(out, world, "Take", {"ink"});
    check(out.str().find(":: Excludes -> ^Boolean") != std::string::npos, "lost selection policy");
    check(out.str().find("Low ^Exclusion") != std::string::npos, "lost rule user");
    check(out.str().find("next : @Nonnegative") != std::string::npos, "lost result binding");
    check(out.str().find("Refill\n            subject : ^Low") != std::string::npos, "lost target");

    std::ostringstream adjustment;
    inspect(adjustment, rules, "Refill");
    check(adjustment.str().find("unless : Count >= 3") != std::string::npos, "lost custom condition");
    check(adjustment.str().find("keeps : @Excludes") != std::string::npos, "hidden exclusion");
    check(adjustment.str().find("next : @Nonnegative") != std::string::npos, "hidden adjustment");
    check(adjustment.str().find("After :") == std::string::npos, "guessed custom policy bounds");

    const auto change = world.preview("Take", {"pen"});
    check(change.change.single().after == Scalar{0} && change.membership.size() == 2, "preview ignored policy");
    check(get<Number>(world.instance({"pen"}).fields, "Count") == 2, "preview wrote stock");
    world.apply("Take", {"pen"});
    check(get<Number>(world.instance({"pen"}).fields, "Count") == 0, "negative stock");
    check(world.find("Low").empty(), "exclusion ignored parent");
    rejects([&] { world.apply("Take", {"pen"}); }, "pen not Stocked");

    world.extend(parse(R"(:: Excludes _
:: Unrelated ^Excludes
:: Subject -> _
operation : ^Adjustment
-> operation.subject
:: Pending ^Collection
is : ^Shipment
where : Quantity > 0
)"));
    check(world.rules().universe == source, "load changed universe");
    rejects([&] { world.extend(parse(":: Filter _")); }, "test:1: reserved role Filter");
    discovery(world.rules());
    check(std::get<Reference>(world.call("Subject", {Reference{"Refill"}})).name == "Low",
          "could not follow a role reference");
    rejects([&] { world.find("Pending"); }, "Pending.is -> ^Shipment [undefined]");

    world.extend(parse(":: Shipment _\nQuantity : ^Integer\n; box ^Shipment\nQuantity : 1"));
    check(world.find("Pending") == std::vector<InstanceId>{{"box"}}, "late subject did not resolve");
    world.apply("Take", {"ink"});
    check(world.find("Low") == std::vector<InstanceId>{{"ink"}}, "lost state or wrong selection");
    world.apply("Refill", {"ink"});
    check(world.find("Low").empty(), "refill did not use current stock");

    world.extend(parse(R"(:: ReserveStock ^Item
    Count : 2
:: Changed ^Exclusion
    from : ^Item
    unless : Count == @ReserveStock.Count
:: Restore ^Adjustment
    subject : ^Changed
    amount : Count = @ReserveStock.Count
)"));
    check(world.matches("Changed", {"pen"}), "lost a definition through a custom selector");
    world.apply("Restore", {"pen"});
    check(!world.instance({"pen"}).changed(), "custom adjustment used the wrong opening value");
}

static void independent(Document universe, const Document& stock) {
    const auto extra = parse(R"(:: Frozen _
keep : @Nonnegative
on : ^Selector
deny : @Never
delta : ^Mutation

:: Never -> ^Boolean
selected : ^Boolean
-> false
)");
    universe.insert(universe.end(), extra.begin(), extra.end());
    World world(compile(stock, std::make_shared<strata::Universe>(universe)));
    world.extend(parse(":: Reserve ^Frozen\non : ^Low\ndelta : Count - 1"));

    const auto result = world.preview("Take", {"ink"});
    check(result.membership.size() == 1, "incorrect projected membership");
    check(result.membership.front().actions == std::vector<std::string>{"Refill"},
          "preview included a permanently denied operation");

    world.apply("Take", {"ink"});
    check(world.find("Reserve").empty(), "action query ignored the veto");
    rejects([&] { world.apply("Reserve", {"ink"}); }, "Reserve rejected for ink");
    world.apply("Refill", {"ink"});
    check(get<Number>(world.instance({"ink"}).fields, "Count") == 6, "wrong adjustment policy");
}

static void contracts() {
    const auto source = [](const std::string& text) {
        return std::make_shared<strata::Universe>(parse(text));
    };
    const std::string shape = ":: Collection _\nis : ^Selector\nwhere : ^Predicate\n";
    rejects([&] { source(":: Action _"); }, "test:1: expected a role for Action");
    const auto custom = source(shape);
    check(custom->roles().count("Collection"), "a refinement needed a callback");
    World mixed(compile(parse(R"(:: Card _
    HP : ^Integer
:: InPlay ^Collection
    is : ^Card
    where : HP > 0
:: Wounded ^Filter
    is : ^InPlay
    where : HP < 4
:: Damage ^Action
    target : ^Wounded
    change : HP - 1
; _ ^Card
    HP : 1 .. 4
)"), custom));
    check(mixed.find("Damage").size() == 3, "native filter lost custom source");
    mixed.apply("Damage", {"i1"});
    check(mixed.find("InPlay").size() == 3, "custom selector missed native update");
    rejects([&] { source(":: Move _\namount : ^Mutation"); }, "test:1: Move needs a ^Selector");
    check(source(":: Move _\nto : ^Selector\namount : ^Mutation")->roles().count("Move"),
          "a change needed a callback");
    rejects([&] { source(":: Move _\nto : ^Selector"); }, "test:1: Move needs a ^Predicate or ^Mutation");

    const std::string conjunction = ":: Both -> ^Boolean\na : ^Boolean\nb : ^Boolean\n-> a and b";
    rejects([&] { source(shape + "a : @Both\nb : @Both\n" + conjunction); },
            "test:5: ambiguous bindings a and b");
    rejects([&] { source(shape + "a : @Test\n:: Test -> ^Boolean\nx : ^Boolean\n-> x"); },
            "test:4: Collection.a -> @Test expected two Booleans returning Boolean");

    const auto only = source(shape + "a : @Both\n" + conjunction);
    rejects([&] { compile(parse(":: Loop ^Collection\nis : ^Loop\nwhere : true"), only); },
            "test:2: cyclic Collection ^Loop");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing project root");
        const auto path = std::string(argv[1]) + "/tests/fixtures/inventory/";
        const auto universe = readFiles({path + "universe.strix"});
        const auto stock = readFiles({path + "stock.strix"});

        inventory(universe, stock);
        independent(universe, stock);
        contracts();
    });
}
