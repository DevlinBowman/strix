// Check that indented fields and named list entries are ordinary typed
// definitions, preserving their positions, inheritance and source sites.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void composition() {
    const auto data = parse(R"(:: Terms _
    Units : ^Integer
    Split : ^Boolean

:: Standard ^Terms
    Units : 1
    Split : false

:: Item _
    Price : ^Terms
    Label : ^String

:: Base ^Item
    Price : @Standard
    Label : "plain"

:: Kit _
    + Items : ^Item
    Count : ^Integer

:: Bundle ^Kit
    + Items :
        Intro : ^Base
            Price : ^Standard
                Units : 7
            Label : "inline"
        @Base
        Outro : ^Bundle.Items.Intro
            Price : ^Bundle.Items.Intro.Price
                Split : true
        @Base
    Count : 4

:: Inherited ^Bundle
    Count : 8
    Extra : ^Standard
        Units : 9

:: Reordered ^Kit
    + Items :
        @Bundle.Items.Outro
        @Bundle.Items.Intro
    Count : 2

:: Repeated ^Kit
    + Items :
        @Bundle.Items.Intro
        @Bundle.Items.Intro
    Count : 2

:: UnitsOf -> ^Integer
    kit : ^Kit

    -> kit.Items.Intro.Price.Units

; copy ^Inherited

; changed ^Inherited
    + Items : @Bundle.Items.Outro | @Base | @Bundle.Items.Intro | @Base
)");

    World world(compile(data));
    const auto read = [&](const std::string& input) {
        return command(world, {}, "S.print " + input).text;
    };

    check(read("@copy.Items") == "@Bundle.Items.Intro | @Base | @Bundle.Items.Outro | @Base\n", "lost order");
    check(read("@copy.Items.1.Price.Units") == "7\n", "lost inline amount");
    check(read("@copy.Items.1.Price.Split") == "false\n", "mutated parent price");
    check(read("@copy.Items.2.Price.Units") == "1\n", "mutated shared price");
    check(read("@copy.Items.3.Price.Split") == "true\n", "lost specialization");
    check(read("@copy.Items.3.Price.Units") == "7\n", "lost inherited amount");
    check(read("@copy.Items.3.Label") == "inline\n", "lost sibling after dedent");
    check(read("@copy.Count") == "8\n", "lost inherited list on leaf");
    check(read("@Bundle.Count") == "4\n", "lost outer field");
    check(read("@Bundle.Items.Outro.Price.Units") == "7\n", "unaddressable definition");
    check(read("@copy.Items.Intro.Price.Units") == "7\n", "lost row name on the live copy");
    check(read("@copy.Items.Outro.^") == "@Bundle.Items.Intro\n", "lost named row parent");
    check(read("? @copy.Items.Intro.Price.Units -> _") == "7\n", "a question lost the named row");
    check(read("? @copy.Items.Absent.Price.Units -> 7") == "false\n", "matched an absent row");
    check(read("@copy.Items.Intro ?type") == "^Bundle.Items.Intro\n", "lost named row type");
    check(read("@copy.Items.Intro.Price.Units ?key") == "Units\n", "lost named row field");
    check(read("@copy.Items.Intro.Price.Units ?owner") == "@Bundle.Items.Intro.Price\n", "lost field owner");
    check(read("@copy.Extra.Units") == "9\n", "could not add a record on a child");
    check(read("UnitsOf @Reordered") == "7\n", "named row depended on position");
    check(read("@Reordered.Items.Intro") == "@Bundle.Items.Intro\n", "a reference acquired a new identity");
    check(read("@Repeated.Items.2") == "@Bundle.Items.Intro\n", "duplicate position was inaccessible");
    rejects([&] { read("@Repeated.Items.Intro"); }, "multiple rows named Intro, use a position");
    rejects([&] { read("? @Repeated.Items.Intro.Price.Units -> _"); }, "multiple rows named Intro, use a position");
    rejects([&] { read("@copy.Items.Base"); }, "no ordered row named Base");

    const auto& nested = world.rules().catalog.definition("Bundle.Items.Intro.Price");
    check(nested.at.line == 24 && nested.parent == "Standard", "lost field site or parent");

    const auto shown = command(world, {}, "@Bundle").text;
    includes(shown, "Intro : ^Base\n            Price : ^Standard\n                Units : 7");
    includes(shown, "        @Base\n        Outro : ^Bundle.Items.Intro");

    for (const auto* address : {"@copy", "@copy.Items", "; copy Items"}) {
        const auto view = command(world, {}, address).text;
        includes(view, "Intro : ^Base\n            Price : ^Standard\n                Units : 7");
        includes(view, "        @Base\n        Outro : ^Bundle.Items.Intro");
    }

    const auto changed = command(world, {}, "@changed").text;
    includes(changed, "+ Items : @Bundle.Items.Outro | @Base | @Bundle.Items.Intro | @Base");
    excludes(changed, "Intro : ^Base");
    const auto state = command(world, {}, ":state").text;
    includes(state, "+ Items : @Bundle.Items.Intro | @Base | @Bundle.Items.Outro | @Base");
    excludes(state, "Intro : ^Base");

    auto model = browserFor(world);
    press(model, "@copy.Items.In\t");
    check(model.input == "@copy.Items.Intro", "missing named row completion");
    press(model, ".Price.Sp\t");
    check(model.input == "@copy.Items.Intro.Price.Split", "missing inherited field completion");
    press(model, "\033");
    press(model, "@Bundle\n");
    includes(model.overlay.text, "Price : ^Bundle.Items.Intro.Price");
}

static void errors() {
    const std::string source = R"(:: Entry _
    Size : ^Integer
:: Other _
:: List _
    + Items : ^Entry
:: Sample ^List
    + Items :
)";
    rejects([&] {
        compile(parse(source + "        One : ^Entry\n            Size : false"));
    }, "test:9: expected a 32-bit integer, got 'false'");

    rejects([&] {
        compile(parse(source + "        Wrong : ^Other"));
    }, "test:8: @Sample.Items.Wrong does not satisfy ^Entry");

    rejects([&] {
        compile(parse(source + "        One : ^Entry\n        One : ^Entry"));
    }, "test:9: duplicate definition Sample.Items.One, first at test:8");
}

int main() {
    return verify([] {
        composition();
        errors();
    });
}
