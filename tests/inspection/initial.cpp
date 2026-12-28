// Check that addressing live and declared identities agrees across code,
// terminal commands and previews, including reads of a different instance.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "language/universe/universe.hpp"

using namespace inspection_test;

static void duel(const Document& game, const UniverseSource& source) {
    World world(compile(game, source));
    auto model = browserFor(world);
    const auto inspectOne = [&](const std::string& query, const std::string& expected) {
        press(model, query + "\n");
        includes(model.overlay.text, expected);
    };

    inspectOne("@Player.Life", "^Integer");
    inspectOne("@Wounded.is", "^Alive");
    inspectOne("@Wounded.where", "Life < FullLife");
    inspectOne("@Hit.target", "^Alive | ^Critical");
    inspectOne("@Vitality.Critical", "Life == 0");
    inspectOne("@Bea.Life", "@Bea.Life : 5");

    world.apply("Hit", {"Bea"});
    inspectOne("@Bea", "* Life : 0");
    includes(model.overlay.text, "Vitality : ^Critical");
    inspectOne("@Bea.Life", "@Bea.Life : 0");
    inspectOne("@Bea.Vitality", "^Critical");
    inspectOne("; Bea", "Vitality : ^Critical");
    check(!world.instance({"Bea"}).fields.count("Vitality"), "stored a derived property");
    press(model, "::state\n");
    includes(model.overlay.text, "; Bea ^Player");
    excludes(model.overlay.text, "Vitality");

    world.apply("Revive", {"Bea"});
    inspectOne("@Vitality Bea", "Vitality : ^Alive");
    inspectOne("; Bea Vitality", "Vitality : ^Alive");
    inspectOne("@Bea.Life", "@Bea.Life : 1");
}

static void copies(const UniverseSource& source) {
    World world(compile(parse(R"(:: Player _
    Life : ^Integer
:: Ada ^Player
    Life : 10
; Ada_1 ^Ada
; Ada_2 ^Ada
:: Hit ^Action
    target : ^Player
    change : Life - 5
:: LifeOf -> ^Integer
    ; player : ^Player
    -> @player.Life
:: Second -> ^Player
    -> @Ada_2
:: SecondLife -> _
    -> @Ada_2.Life
:: Behind ^Filter
    is : ^Player
    where : Life < @Ada.Life
:: Ahead ^Filter
    is : ^Player
    where : Life > @Ada_2.Life
:: Equal ^Filter
    is : ^Player
    where : Life == (LifeOf @Ada_2)
:: Restore ^Action
    target : ^Behind
    change : Life = @Ada.Life
)"), source));

    const InstanceId first{"Ada_1"};
    const InstanceId second{"Ada_2"};
    check(world.matches("Player", second) && world.matches("Ada", first), "lost ancestry");
    check(world.rules().functions.at("SecondLife").output == "Integer", "lost field type");
    check(!world.rules().symbols.find("Ada_2.Life"), "invented a symbol for a field");
    check(std::get<InstanceId>(world.call("Second")) == second, "lost identity");

    std::ostringstream out;
    preview(out, world, "Hit", second);
    includes(out.str(), "Behind : false -> true");
    includes(out.str(), "Ahead Ada_1 : false -> true");
    includes(out.str(), "Equal Ada_1 : true -> false");
    check(!world.instance(second).changed(), "preview changed the instance");

    world.apply("Hit", second);
    check(world.matches("Ahead", first) && !world.matches("Ahead", second), "wrong comparison");
    check(!world.matches("Equal", first) && world.matches("Equal", second), "helper read stale data");
    check(std::get<Number>(world.call("SecondLife")) == 5, "function read the opening value");

    auto model = browserFor(world);
    press(model, "@Ada\n");
    includes(model.overlay.text, ":: Ada ^Player");
    press(model, "@Ada.Life\n");
    includes(model.overlay.text, "@Ada.Life : 10");
    press(model, "@Ada_1.Life\n");
    includes(model.overlay.text, "@Ada_1.Life : 10");
    press(model, "@Ada_2\n");
    includes(model.overlay.text, "; Ada_2 ^Ada");
    includes(model.overlay.text, "* Life : 5");
    press(model, ":LifeOf @Ada_2\n");
    includes(model.overlay.text, "-> 5");

    const auto saved = world.eligibility("Ahead", first);
    check(saved.accepted() && saved.observed.size() == 2, "missing remote observation");
    world.apply("Restore", second);
    check(!world.instance(second).changed(), "restoration left a changed marker");
    check(!world.matches("Ahead", first), "restored comparison stayed true");
    includes(trace(saved).text, "* Life : 5");

    for (const auto& change : {"@Life = 1", "@Life + 1"}) {
        const std::string action = ":: Bad ^Action\ntarget : ^Player\nchange : ";
        rejects([&] { compile(parse(action + change), source); }, "test:3: @Life is read-only");
    }
}

static void references() {
    World world(compile(parse(R"(:: Item _
    Count : ^Integer
    Ready : ^Boolean
:: Stock ^Item
    Count : 7
    Ready : true
:: Sample.Count ^Stock
    Count : 2
:: Exact -> ^Item
    -> @Sample.Count
:: CountNow -> ^Integer
    ; item : ^Item
    -> @item.Count
:: Waiting -> ^Integer
    -> @Late.Count
:: Active ^Filter
    is : ^Item
    where : @Sample.Ready
:: Use ^Action
    target : ^Active
    change : Count - 1
; Sample ^Stock
    Count : 4
)")));
    auto model = browserFor(world);
    press(model, "@Sample.Count\n");
    includes(model.overlay.text, ":: Sample.Count ^Stock");
    check(std::get<Reference>(world.call("Exact")).name == "Sample.Count", "hid a qualified definition");
    press(model, ":CountNow Sample\n");
    includes(model.overlay.text, "-> 4");
    check(world.matches("Active", {"Sample"}), "failed to link the opening after its first use");

    const auto generated = world.create("Stock");
    world.apply("Use", generated);
    press(model, "@" + generated.name + ".Count\n");
    includes(model.overlay.text, "Count : 6");

    includes(world.rules().symbols.problem("Waiting"), "@Late.Count [undefined]");
    world.extend(parse("; Late ^Stock\nCount : 11"));
    world.apply("Use", {"Late"});
    check(std::get<Number>(world.call("Waiting")) == 10, "lost a late update");
    check(!world.rules().symbols.find("Late.Count"), "kept a phantom symbol after loading");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing root");
        references();
        const std::string root = argv[1];
        const auto game = duelFixture(root);
        const auto module = readFiles({root + "/universes/strata.strix"});
        const UniverseSource authored = std::make_shared<strata::Universe>(module);

        for (const auto& source : {UniverseSource{}, authored}) {
            duel(game, source);
            copies(source);
        }
    });
}
