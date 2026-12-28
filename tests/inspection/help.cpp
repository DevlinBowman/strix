// Exercise the built-in guides against the published tutorial and verify
// that looking up examples leaves the reader's World untouched.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "application/help/help.hpp"
#include "application/project/project.hpp"
#include "inspection/manual/chapters.hpp"
#include "language/universe/universe.hpp"

using namespace inspection_test;

static void lookup(World& world) {
    const auto ask = [&](const std::string& topic) {
        return command(world, {}, ":help " + topic).text;
    };

    const auto state = command(world, {}, ":state").text;
    const auto home = ask("");
    const auto commands = ask("commands");
    for (const auto& item : help::catalog()) {
        includes(home, item.name);
        includes(commands, item.name);
        includes(ask(item.name), item.example);
    }
    includes(ask("context"), ":context <address> [subject]");
    includes(ask("  :PREVIEW  "), ":preview Hit North");
    includes(ask("symbols"), "?count");
    includes(ask("?count"), "?count");
    includes(ask("@"), "Identify a particular address");
    includes(ask("S.string.split"), "delimiter");
    includes(ask("S.string.split"), "literal match");
    includes(ask("library"), "S.math.sum");
    includes(ask("actions"), "Heal <Wounded>");
    includes(ask("functions"), "RemainingLife");
    includes(ask("filters"), "^Wounded");
    includes(ask("definitions"), "^Player");
    includes(ask("world"), "Heal <");
    includes(ask("@North"), "North");
    includes(ask("Heal"), ":context Heal");
    includes(ask("no-such-topic"), ":help manual");
    ask("Hit North");
    ask(":load nonexistent.strix");
    ask(":new Player");
    check(command(world, {}, ":state").text == state, "help changed the World");

    excludes(ask("definitions"), "^Later");
    world.extend(parse(":: Later _"));
    includes(ask("definitions"), "^Later");
}

static void manual() {
    const auto index = help::lookup("manual");
    includes(index, "Ask a question");
    includes(index, "Integer math");
    excludes(index, "Give five copies of one card independent HP.");
    includes(help::lookup("syntax"), "Keywords and source syntax");
    includes(help::lookup("world"), "Open a project");
    includes(help::lookup("search membership"), "Manual matches");
    includes(help::lookup("capture the context of a subject"), ":context North.Life");
    for (const auto& chapter : inspection::manual::chapters()) {
        const auto page = help::lookup(chapter.number);
        includes(page, chapter.title);
        excludes(page, "```");
        excludes(page, "](../");
    }
}

static void tutorial(World& world) {
    const auto enter = [&](const std::string& line) {
        return command(world, {}, line).text;
    };

    includes(enter(":issues"), "No unresolved references");
    includes(enter(":help Repair"), "Repair <Damaged>");
    includes(enter(":describe Owner"), "Card.Owner");
    includes(enter("@c4.Owner.Life"), "10");

    includes(enter("? ^Damaged"), "[3] c2 c4 c5");
    includes(enter(":preview Repair c5"), "HP : 3 -> 4");
    includes(enter("@c5.HP"), "HP : 3");
    enter("Repair c5");
    includes(enter("? ^Damaged"), "[2] c2 c4");
}

static void prompt(World& world) {
    auto browser = browserFor(world);
    press(browser, "::hel\t:con\t");
    check(browser.input == ":help :context", "help completion missed a command");
    press(browser, "\n");
    includes(browser.overlay.text, ":context North.Life");

    auto topic = browserFor(world);
    press(topic, "::help prev\t");
    check(topic.input == ":help preview", "missed a command without its colon");
    press(topic, "\033::help manual Ask\t");
    check(topic.input == ":help manual Ask a question", "missed a section title");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        const auto project = readProject(std::filesystem::path(argv[1]) / "examples/tutorial");
        const auto universe = std::make_shared<strata::Universe>(readFiles(project.universe));
        World world(compile(readFiles(project.world), universe));

        tutorial(world);
        lookup(world);
        manual();
        prompt(world);
    });
}
