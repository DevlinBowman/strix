// Check that order, duplicates and field contracts survive realization, inspection and staged actions.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void sequences() {
    World world(compile(parse(R"(+ steps : 3 | -2 | 3
:: Unit _
    HP : ^Integer
    + Words : ^String
    + Targets : ^Unit

; a ^Unit
    HP : 10
    + Words :
        "a | b"
        "end"
    + Targets : @b | @a | @b

; b ^Unit
    HP : 5
    + Words :
    + Targets :

:: Hit ^Action
    target : ^Unit
    + Amounts : 1 | 2
    points : ^Integer
    change : HP - points
)")));
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    const auto& fields = world.instance({"a"}).fields;

    check(get<Ordered>(fields, "Words").size() == 2, "split a quoted pipe");
    includes(run("@a.Words"), R"(+ @a.Words : "a | b" | "end")");
    includes(run("b.Words ?count"), "-> 0");
    includes(run("steps >> _ > 0"), "3 | 3");
    includes(run("a.Targets >> _.HP < 8"), "[2] b b");
    includes(run("a.Targets ?lowest HP"), "; b");
    includes(run("Hit.Amounts ?count"), "-> 2");
    run(":preview a.Targets >> Hit 1");
    includes(run("@b.HP"), ": 5");
    run("a.Targets >> Hit 1");
    includes(run("@b.HP"), ": 3");
    run("Hit.Amounts >> Hit a _");
    includes(run("@a.HP"), ": 6");

    run("+ list : 1 | 2 | 2");
    includes(run("list ?count"), "-> 3");
    run("+ list : \"a\" | \"b\"");
    includes(run("list >> _ == \"b\""), " : \"b\"");
    run("+ models : @Unit | @Hit | @Unit");
    includes(run("models >> _ == @Unit"), "@Unit | @Unit");
    includes(run("@steps"), "3 | -2 | 3");

    const auto state = parse(run(":state"));
    const auto& restored = required(state.front(), "Targets");
    check(restored.ordered && restored.entries.size() == 3, "lost ordered state");
}

static void contracts() {
    rejects([] { parse(":: A _\n+ N : 1 || 2"); }, "test:2: empty ordered item");
    rejects([] { compile(parse(":: A _\n+ N : ^Integer\n:: B ^A\n+ N : false")); },
            "test:4: expected a 32-bit integer, got 'false'");
    rejects([] { compile(parse(":: A _\nN : ^Integer\n:: B ^A\n+ N : 1")); },
            "test:4: ordered field mismatch for N");

    World world(compile(parse(":: A _\n+ N : 1 | 2\n:: B ^A\n+ N : 9\n; a ^A\n; b ^B")));
    check(get<Ordered>(world.instance({"a"}).fields, "N").size() == 2, "overwrote parent");
    check(get<Ordered>(world.instance({"b"}).fields, "N") == Ordered{9}, "expected replacement");
}

int main() {
    return verify([] {
        sequences();
        contracts();
    });
}
