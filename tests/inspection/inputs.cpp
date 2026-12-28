// Exercise the same action inputs through native, assigned, prompt and browser
// requests. Rejection must leave no input behind for a future invocation.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static World makeWorld() {
    return World(compile(parse(R"(:: Unit _
    Life : ^Integer
    Attack : ^Action

; Ada ^Unit
    Life : 10
    Attack : @Hit

:: Hit ^Action
    target : ^Unit
    damage : ^Integer
    change : Life - damage
)")));
}

static void inputs(World world) {
    const InstanceId ada{"Ada"};
    const auto forecast = world.preview("Hit", ada, {Number{3}});
    check(forecast.change.single().after == Scalar{7}, "wrong proposal");
    check(!world.instance(ada).changed(), "preview changed target");

    rejects([&] { world.apply("Hit", ada); }, "test:12: Hit expects 2 arguments");
    rejects([&] { world.apply("Hit", ada, {true}); }, "test:11: Hit.damage expected ^Integer, got ^Boolean");
    rejects([&] { world.apply("Hit", ada, {Number{1}, Number{2}}); }, "test:12: Hit expects 2 arguments");
    check(!world.instance(ada).changed(), "rejected call wrote a value");

    const auto hit = world.apply("Hit", ada, {Number{2}});
    check(hit.single().after == Scalar{8} && hit.delta() == -2, "stale preview input");
    std::ostringstream out;
    preview(out, forecast);
    includes(out.str(), "damage : 3");
    includes(out.str(), "Life : 10 -> 7");
}

static void prompt(World world) {
    includes(command(world, {}, ":preview Ada.Attack Ada 4").text, "Life : 10 -> 6");
    includes(command(world, {}, "Ada.Attack Ada 2").text, "Life : 10 -> 8");
    includes(command(world, {}, ":preview Hit Ada @Ada.Life").text, "damage : 8");
    includes(command(world, {}, "Hit Ada 1").text, "Life : 8 -> 7");
}

static void browserInput(World world) {
    auto browser = browserFor(world);
    press(browser, "a/Hit\n\np");
    check(browser.mode == Mode::arguments, frame(browser));
    includes(frame(browser), ":preview Hit Ada");
    press(browser, "3\n");
    check(browser.mode == Mode::confirm, "missing confirmation");
    includes(browser.overlay.text, "Life : 10 -> 7");
    press(browser, "\033");
    check(!world.instance({"Ada"}).changed(), "cancel wrote a value");

    press(browser, "p(#(+(2 | 3)) + 1)\n");
    check(browser.mode == Mode::confirm, "browser bypassed the interpreter");
    includes(browser.overlay.text, "Life : 10 -> 7");
    press(browser, "\033");

    press(browser, "p2\ny");
    check(get<Number>(world.instance({"Ada"}).fields, "Life") == 8, "used canceled input");
}

int main() {
    return verify([] {
        const auto world = makeWorld();
        inputs(world);
        prompt(world);
        browserInput(world);
    });
}
