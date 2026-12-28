// Check that authored and interactive output reads the same World without entering play.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void opening() {
    const auto program = compile(parse(R"(S.print "Opening"
S.print Double @Ada.Life

:: Player _
    Life : ^Integer

; Ada ^Player
    Life : 5

:: Double -> ^Integer
    x : ^Integer
    -> x * 2

S.print @Ada.Life
S.print ^Player ?count
)"));

    World world(program);
    const auto report = printStatements(world, program.output);
    check(report.text == "Opening\n10\n5\n1\n", "lost opening order or forward references");
    check(world.bindings().empty(), "S.print created a binding");
    check(!world.rules().symbols.find("S.print"), "S.print entered the rulebook");

    check(command(world, {}, "S.print Double (2 + 3)").text == "10\n", "lost expression grouping");
    const auto call = command(world, {}, "Double 6");
    check(call.text == "-> 12\n", "opening output repeated on a call");
    rejects([] { compile(parse(":: F -> _\n    -> S.print 4")); },
            "test:2: S.print is an inspection statement, expected a value");
}

static void interactive(const std::string& root) {
    World world(compile(duelFixture(root)));
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    const auto initial = run(":state");
    check(run("S.print \"Hello: World\"") == "Hello: World\n", "quoted string");
    check(run("S.print \"\\x1b[0m\"") == "\\x1b[0m\n", "terminal control in output");
    check(run("S.print 2 + 3 * 4") == "14\n", "operator precedence");
    check(run("S.print false and (1 / 0 == 0)") == "false\n", "lost short circuit");
    check(run("S.print RemainingLife Bea") == "5\n", "function argument");
    check(run("S.print ? @Heal.target -> _") == "[1] Bea\n", "relationship answer");
    check(run("S.print ^Player >> _.Life > 0 ?count") == "2\n", "population query");

    World control = world;
    run("S.print 1 .. 100 ?random");
    run("S.print ^Player ?random");
    check(run("1 .. 100 ?random") == command(control, {}, "1 .. 100 ?random").text, "consumed a draw");

    for (const auto* line : {"S.print Hit Ada", "S.print ^Player >> Hit", "S.print 1 .. 3 >> Hit Ada"}) {
        rejects([&] { run(line); }, "./<input>:1: S.print cannot run an action");
    }
    check(initial == run(":state") && world.bindings().empty(), "S.print changed the World");

    run("hp : Ada.Life");
    run("before : @hp");
    run("Hit Ada");
    check(run("S.print @before - @hp") == "5\n", "binding capture");
    check(run("S.print @Ada.Life") == "5\n", "stale live value");

    auto browser = browserFor(world);
    press(browser, ":S.print @Ada.Life\n");
    check(browser.overlay.text == "5\n", "browser output");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected Strix root");
        opening();
        interactive(argv[1]);
    });
}
