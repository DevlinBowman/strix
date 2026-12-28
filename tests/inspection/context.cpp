// Verify that one context report connects the current value to its sources,
// requirements and opening state without granting permission to change it.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "application/session/log.hpp"
#include "inspection/context.hpp"

using namespace inspection_test;

static void fieldHistory(const std::string& root) {
    World world(compile(duelFixture(root)));
    InputLog log;
    const auto submit = [&](const std::string& query) {
        return log.submit(world, {}, query).text;
    };

    const auto opening = submit(":context Ada.Life");
    includes(opening, "@Ada.Life : 10");
    includes(opening, "Life : ^Integer");
    includes(opening, "Wounded.where");
    excludes(opening, "Ward : ^Integer");
    includes(submit(":context Heal Ada"), "Rejected by  Wounded");
    submit("fixed : @Ada.Life");

    submit("Hit Ada");
    submit("health : Ada.Life");
    const auto changed = submit(":context @health");
    includes(changed, "@health -> @Ada.Life");
    includes(changed, "@Ada.Life : 5");
    includes(changed, "Opening : 10");
    const auto fixed = submit(":context fixed");
    includes(fixed, "@fixed : 10");
    includes(fixed, "Type  ^Integer");
    excludes(fixed, "Holder");
    includes(submit(":log 1"), opening);
    excludes(submit(":log 1"), "@Ada.Life : 5");

    const auto before = submit(":state");
    includes(submit(":context Heal Ada"), "Heal Ada : true");
    const auto derived = submit(":context Ada.Vitality");
    includes(derived, "Alive : Life > 0");
    includes(derived, "@Ada.Life : 5");
    check(derived.find("@Ada.Life") == derived.rfind("@Ada.Life"), "repeated read");
    includes(submit(":context Wounded"), "Life < FullLife");
    includes(submit(":context Wounded.where"), "is : ^Alive");
    includes(submit(":context RemainingLife"), "subject.Life");
    check(submit(":state") == before, "inspection changed the duel");
}

static void inheritance() {
    World world(compile(parse(R"(:: Unit _
    HP : ^Integer
        - Meaning : "Current health"
    Locked : ^Boolean

:: Guard ^Unit
    HP : 1
    Locked : false

:: Scout ^Guard
    HP : 4

:: Squad _
    ; Leader : ^Unit

; copy ^Scout
    HP : 3

; group ^Squad
    Leader -> @copy

:: Available -> ^Integer
    ; unit : ^Unit
    ->
        if : unit.Locked
        then : 0
        else : unit.HP
)", "units.strix")));

    const auto field = command(world, {}, ":context group.Leader.HP").text;
    includes(field, "@group.Leader.HP -> @copy.HP");
    includes(field, "@group.Leader : ; copy");
    includes(field, "Lineage  ^Scout  ^Guard  ^Unit");
    includes(field, "HP : ^Integer");
    includes(field, "Meaning : \"Current health\"");
    includes(field, "HP : 1");
    includes(field, "HP : 4");
    includes(field, "HP : 3");
    includes(field, "units.strix:2");
    excludes(field, "Locked");

    const auto context = inspection::context(world, "copy.HP");
    check(context.sources.size() == 3 && context.opening, "lost inheritance or override");
    check(context.sources.front().name == "Unit", "overrides precede their contract");
    includes(command(world, {}, ":context Unit.HP").text, "Declared without a value");
    const auto copy = command(world, {}, ":context copy").text;
    includes(copy, "Locked : false");
    includes(copy, "@group.Leader -> @copy");
    includes(command(world, {}, ":context Scout").text, ":: Guard ^Unit");
    const auto branch = command(world, {}, ":context Available.else").text;
    includes(branch, "if : unit.Locked");
    includes(branch, "Unit.HP : ^Integer");
    excludes(branch, "Available.if");
}

static void incomplete(const std::string& root) {
    World world(compile(readFiles({root + "/tests/fixtures/discovery/sentry.strix"})));
    const auto uses = command(world, {}, ":context Operative.Morale").text;
    includes(uses, "Operative [undefined]");
    includes(uses, "Operative.Morale : ^Integer");
    includes(uses, "Suppress.change");
    excludes(uses, "Mobilize");

    World pending(compile(parse("; waiting ^Future")));
    includes(command(pending, {}, ":context waiting").text, "Pending");
    check(pending.instances().empty(), "inspected a pending request by opening it");
}

static void prompt(const std::string& root) {
    World world(compile(duelFixture(root)));
    auto browser = browserFor(world);
    press(browser, "::con\tAda.Li\t");
    check(browser.input == ":context Ada.Life", "context completion missed a field");
    press(browser, "\n");
    includes(browser.overlay.text, "Wounded.where");
    press(browser, "::context @Heal Be\t");
    check(browser.input == ":context @Heal Bea", "context completion missed a subject");

    const auto usage = "expected :context <address> [subject]";
    rejects([&] { command(world, {}, ":context"); }, usage);
    rejects([&] { command(world, {}, ":context Heal Ada now"); }, usage);
    rejects([&] { command(world, {}, ":context Ada.Life Bea"); }, "expected :context <rule> <subject>");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        fieldHistory(argv[1]);
        inheritance();
        incomplete(argv[1]);
        prompt(argv[1]);
    });
}
