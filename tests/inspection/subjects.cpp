// Follow one of five copies through selection, preview, application and
// inspection. The same inputs must work in a source file and the browser.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static World copies() {
    return World(compile(parse(R"(target : c4
health : target.HP
previous : @target.HP
weakest : ^DamagedGuard ?lowest HP
chosen : @(^DamagedGuard ?lowest HP)
copies : ^Guard
damaged : copies >> _.HP < 4

:: Card _
    HP : ^Integer

:: Guard ^Card
    HP : 4

; c1 ^Guard
; c2 ^Guard
    HP : 2
; c3 ^Guard
; c4 ^Guard
    HP : 2
; c5 ^Guard
    HP : 3

:: DamagedGuard ^Filter
    is : ^Guard
    where : HP < 4

:: Damage ^Action
    target : ^Card
    amount : ^Integer
    change : HP - amount

:: ReadHP -> ^Integer
    ; card : ^Card
    -> @card.HP
)")));
}

static void selection(World world) {
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    check(world.find("Guard").size() == 5, "lost a copy");
    check(world.find("DamagedGuard") == std::vector<InstanceId>{{"c2"}, {"c4"}, {"c5"}}, "wrong candidates");
    includes(run("target ?id"), "; c4");
    includes(run("health ?owner"), "; c4");
    includes(run("health ?key"), "-> HP");
    includes(run("health ?type"), "^Integer");
    includes(run("target ?type"), "^Guard");
    includes(run("weakest ?id"), "; c2");
    includes(run("chosen ?id"), "; c2");

    run("alias : health");
    run("saved : target ?id");
    run("target : c1");
    includes(run("ReadHP target"), "-> 4");
    includes(run("ReadHP saved"), "-> 2");
    run(":preview Damage saved 1");
    includes(run("@health"), ": 2");
    includes(run("weakest ?id"), "; c2");

    run("Damage saved 1");
    includes(run("@alias"), ": 1");
    includes(run("@previous"), ": 2");
    includes(run("weakest ?id"), "; c4");
    includes(run("chosen ?id"), "; c2");
    includes(run("@chosen.HP"), ": 2");
    includes(run("@target.HP"), ": 4");
    includes(run("@c3.HP"), ": 4");
    includes(run("@c5.HP"), ": 3");

    run("Damage weakest health");
    includes(run("@health"), ": 0");
    includes(run("saved ?has HP"), "true");
    includes(run("saved.HP ?exists"), "true");
    includes(run("saved.Cost ?exists"), "false");
    includes(run("saved.Cost.Missing ?exists"), "false");
    includes(run("saved.HP.Missing ?exists"), "false");
    includes(run("saved ?has Cost"), "false");
    includes(run("Card ?has HP"), "true");
    includes(run("Card.HP ?exists"), "false");
    includes(run("previous ?value"), "-> 2");
    includes(run("chosen ?id"), "; c2");
}

static void populations(World world) {
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    const auto matches = world.answer(request("^Guard >> _.HP < 4"));
    check(std::get<InstanceList>(matches) == world.find("DamagedGuard"), "inline filter disagreed with named filter");
    includes(run("@damaged"), "[3] c2 c4 c5");
    includes(run("damaged >> _.HP == 2"), "[2] c2 c4");
    includes(run("damaged ?count"), "-> 3");
    includes(run("damaged ?lowest HP"), "; c2");

    run("pinned : @(damaged >> _.HP == 2)");
    run("picked : pinned ?random");
    const auto id = subjectId(world, "picked");
    check(id.name == "c2" || id.name == "c4", "picked outside the filtered set");
    run(":preview Damage picked 1");
    check(subjectId(world, "picked") == id, "preview rerolled target");
    includes(run("@picked.HP"), ": 2");
    run("Damage picked 1");
    check(subjectId(world, "picked") == id, "action rerolled target");
    includes(run("@picked.HP"), ": 1");
    includes(run("pinned >> _.HP == 1"), "[1] " + id.name);
    includes(run("@pinned"), "[2] c2 c4");
    includes(run("damaged >> _.HP == 2 ?count"), "-> 1");

    rejects([&] { run("picked : damaged >> _.HP < 0 ?random"); }, "no matches for ^Guard");
    check(subjectId(world, "picked") == id, "failed draw destroyed the prior choice");
    rejects([&] { run("Damage damaged 1"); }, "expected an instance at damaged");
    rejects([&] { run("damaged : ^Guard >> _.HP"); },
            "Guard needs Guard.HP : ^Boolean [incompatible] at <input>");
    includes(run("@damaged"), "[3] c2 c4 c5");
    includes(run("ReadHP picked"), "-> 1");
}

static void errors(World world) {
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    rejects([&] { run("c4 : c1"); }, "cannot shadow c4");
    rejects([&] { run("target : @c4.Missing"); }, "missing field at @c4.Missing");
    rejects([&] { run("target : @(^Card ?lowest Missing)"); }, "expected an integer at @c1.Missing");
    rejects([&] { run("Damage health 1"); }, "expected an instance at health");
    rejects([&] { run("previous ?owner"); }, "expected a field before ?owner");
    rejects([&] { run("target ?bogus"); }, "unknown request ?bogus");
    includes(run("target ?id"), "; c4");

    rejects([&] { world.extend(parse("first : c2\nbad : missing")); }, "test:2: unknown subject missing");
    check(!world.bindings().count("first"), "published a failed extension");
    world.extend(parse("other : c2\n:: Empty ^Card"));
    includes(run("other ?id"), "; c2");
    rejects([&] { run("chosen : @(^Empty ?lowest HP)"); }, "no matches for ^Empty");
    includes(run("chosen ?id"), "; c2");
    run("waiting : ^Empty ?lowest HP");
    includes(run("waiting ?exists"), "false");
    world.extend(parse("; next ^Empty\n    HP : 5"));
    includes(run("waiting ?id"), "; next");
}

int main() {
    return verify([] {
        const auto world = copies();
        selection(world);
        populations(world);
        errors(world);
    });
}
