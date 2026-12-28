// Check discovery, live reads and re-linking through the same world and
// terminal interfaces used by an author. Calls must never mutate a subject.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"

using namespace strix;

static void includes(const std::string& text, const std::string& part) {
    check(text.find(part) != std::string::npos, "missing '" + part + "' in\n" + text);
}

static std::string view(const World& world, const std::string& name) {
    std::ostringstream out;
    inspect(out, world.rules(), name);
    return out.str();
}

static void combat(const std::string& path) {
    World world(compile(readFiles({path + "/combat.strix"})));
    const auto unresolved = view(world, "Max");
    includes(unresolved, "Status       Undefined");
    includes(unresolved, "input 1 : ^Integer");
    includes(unresolved, "CanHurt");
    includes(view(world, "Damage"), "attacker.Power : ^Integer");
    includes(view(world, "Damage"), "defender.Armor : ^Integer");

    const InstanceId guard{"guard1"};
    const InstanceId runner{"runner1"};
    const Reference model{"Stone_Guard"};
    world.apply("Harden", runner);
    world.extend(readFiles({path + "/numbers.strix"}));
    check(world.rules().symbols.problem("CanHurt").empty(), "call dependency still missing");

    const auto damage = [&](const Scalar& a, const Scalar& b) {
        return std::get<Number>(world.call("Damage", {a, b}));
    };
    check(damage(model, Reference{"River_Runner"}) == 4, "definition calculation");
    check(damage(guard, runner) == 1, "lost live override or replayed opening");
    check(damage(model, runner) == 1, "mixed definition and instance");
    check(std::get<bool>(world.call("CanHurt", {guard, runner})), "composed call");
    check(!std::get<bool>(world.call("CanHurt", {runner, runner})), "same instance compared unequal");
    rejects([&] { world.call("CanHurt", {model, runner}); },
            path + "/combat.strix:32: CanHurt.attacker requires a live instance");

    world.apply("Harden", runner);
    check(damage(guard, runner) == 0, "cached a previous invocation");
    check(get<Number>(world.instance(runner).fields, "Armor") == 5, "evaluation wrote live state");

    std::ostringstream out;
    out << command(world, {}, "Factorial 6").text;
    out << command(world, {}, "Double -4").text;
    out << command(world, {}, "Damage @Stone_Guard runner1").text;
    check(out.str() == "-> 720\n-> -8\n-> 0\n", "terminal arguments");
}

static void discovery() {
    World world(compile(parse(R"(:: Safe -> ^Integer
enabled : ^Boolean
n : ^Integer
->
if : enabled
then : Missing n
else : 0

:: Later -> _
; target : ^Unit
-> target.Count + 1

:: Unfinished -> ^Boolean
x : _

:: Conflict -> ^Boolean
-> 4
)")));
    includes(view(world, "Missing"), "-> ^Integer");
    includes(view(world, "Unit"), "Count : ^Integer");
    includes(view(world, "Unfinished"), "needs ->");
    includes(view(world, "Conflict"), "expected ^Boolean");
    check(std::get<Number>(world.call("Safe", {false, 7})) == 0, "forced unreachable missing function");
    rejects([&] { world.call("Safe", {true, 7}); }, "test:6: Safe.then -> Missing [undefined]");

    world.extend(parse(R"(:: Unit _
Count : ^Integer
; thing ^Unit
Count : 41

:: Missing -> _
value : ^Integer
-> value * 2
)"));
    check(std::get<Number>(world.call("Later", {InstanceId{"thing"}})) == 42, "typed subject");
    check(std::get<Number>(world.call("Safe", {true, 7})) == 14, "unresolved call was not relinked");
    const auto report = view(world, "Unit");
    includes(report, "Count : ^Integer [satisfied]");
}

static void references() {
    World world(compile(parse(R"(:: Policy _
    Choose : @Double

:: Double -> ^Integer
    x : ^Integer

    -> x + x

:: Read -> _
    policy : ^Policy

    -> policy.Choose

:: Identity -> _
    value : _

    -> value
)")));
    const Reference fn{"Double"};
    check(std::get<Reference>(world.call("Identity", {fn})) == fn, "lost callable identity");
    check(std::get<Reference>(world.call("Read", {Reference{"Policy"}})) == fn, "lost policy link");
    rejects([&] { world.create("Double"); }, "<create>: unknown definition ^Double");
}

static void contracts() {
    World world(compile(parse(R"(:: Unit _
Armor : ^String

:: Defense -> _
unit : ^Unit
-> unit.Armor - 1

:: Narrow -> ^Integer
; subject : _
-> subject.Armor + 1

:: Number -> ^Integer
value : ^Integer
-> value

:: Broken -> ^Integer
-> Number true

:: Describe -> ^Atom
n : ^Integer
->
if : n == 0
then : Empty
else : Present

:: Echo -> ^String
message : ^String
-> message

:: Implicit -> ^Integer
-> Pending 1 2
)")));
    includes(view(world, "Unit"), "Armor : ^Integer [incompatible]");
    includes(view(world, "Defense"), "unit.Armor : ^Integer");
    includes(view(world, "Broken"), "expected ^Integer");
    includes(view(world, "Pending"), "input 2 : ^Integer");
    includes(view(world, "Pending"), "-> ^Integer");
    check(!world.rules().symbols.find("Empty"), "declared atom created a dependency");
    check(std::get<Atom>(world.call("Describe", {0})).text == "Empty", "lost atom");
    rejects([&] { world.call("Narrow", {Reference{"Unit"}}); }, "test:9: Narrow.subject requires a live instance");

    std::ostringstream out;
    out << command(world, {}, "Echo \"words and  spaces\"").text;
    check(out.str() == "-> \"words and  spaces\"\n", "spaces in string changed");

    rejects([&] { world.extend(parse(":: Number -> _\n-> false", "new")); },
            "new:1: duplicate definition Number, first at test:12");
    check(std::get<Number>(world.call("Number", {4})) == 4, "failed load changed an existing function");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing function examples");
        combat(argv[1]);
        discovery();
        references();
        contracts();
    });
}
