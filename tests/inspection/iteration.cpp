// Check ordered updates across independent copies and ensure a late
// refusal rolls back the entire selection in an ordinary World.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void repeatedCopies() {
    World world(compile(parse(R"(:: Guard _
    HP : ^Integer

; _ ^Guard
    HP : 1 .. 4

:: Damage ^Action
    target : ^Guard
    amount : ^Integer
    change : HP - amount
)")));
    const auto ids = world.find("Guard");
    check(ids.size() == 4, "range did not realize four independent copies");

    command(world, {}, "^Guard >> _.HP % 2 == 0 >> Damage _ 1");
    check(world.find("Guard") == ids, "replaced generated identities");
    const auto result = world.answer(request("^Guard >> _.HP % 2 == 1"));
    check(std::get<InstanceList>(result) == ids, "missed a generated target");
}

static void lateRefusal(const std::string& root) {
    World world(compile(duelFixture(root)));
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };

    // Ada qualifies first, but Bea has already recovered.
    run("Hit Ada");
    run("Heal Bea");
    includes(run("? ^Wounded"), "[1] Ada");

    for (const auto* line : {":preview ^Player >> Heal", "^Player >> Heal"}) {
        rejects([&] { run(line); }, "Bea not Wounded");
        includes(run("@Ada.Life"), ": 5");
        includes(run("@Bea.Life"), ": 10");
    }

    includes(run(":preview ^Wounded >> Heal"), "Life : 5 -> 10");
    includes(run("@Ada.Life"), ": 5");
    run("^Wounded >> Heal");
    includes(run("@Ada.Life"), ": 10");
    includes(run("^Wounded >> Heal"), "(none)");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing fixture root");
        repeatedCopies();
        lateRefusal(argv[1]);
    });
}
