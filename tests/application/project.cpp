// Verify that project membership and universe selection change what is
// available to a world without changing how its declarations are linked.
#include "check.hpp"
#include "cli/cli.hpp"
#include "runtime/world.hpp"
#include "application/project/project.hpp"

#include <chrono>
#include <fstream>

using namespace strix;
namespace fs = std::filesystem;

static World openWorld(std::vector<std::string> arguments) {
    char program[] = "strix";
    std::vector<char*> argv{program};
    for (auto& value : arguments) argv.push_back(value.data());

    return World(loadGame(static_cast<int>(argv.size()), argv.data()));
}

static void examples(const fs::path& root) {
    const auto inventory = root / "inventory";
    auto stock = openWorld({inventory.string()});
    check(stock.find("Low") == std::vector<InstanceId>{{"pen"}}, "missing Inventory policy");
    check(!stock.rules().symbols.find("Project"), "project declaration became a world type");
    check(!stock.rules().symbols.find("Nonnegative"), "universe helper leaked into the world");

    stock.apply("Take", {"pen"});
    check(get<Number>(stock.instance({"pen"}).fields, "Count") == 0, "lost inventory floor");

    const auto decks = root / "decks";
    auto match = openWorld({(decks / projectFile).string()});
    check(match.rules().universe && match.find("Player").size() == 2, "missing shared universe or seats");
    check(match.rules().clauses.count("Sting"), "match did not link to Strata");

    rejects([&] { openWorld({"--no-universe", decks.string()}); },
            "open a project on its own or pass explicit source files");
}

static void write(const fs::path& path, const std::string& contents) {
    fs::create_directories(path.parent_path());

    std::ofstream output(path);
    output << contents;
    output.close();
    check(output.good(), "could not write " + path.string());
}

static void membership(const fs::path& root) {
    write(root / projectFile, ":: Depot ^Project\nUniverse : \"my rules\"\n");
    write(root / "my rules/filter.strix", ":: Available _\nis : ^Selector\nwhere : ^Predicate\n");
    write(root / "my rules/actions/send.strix", ":: Send _\nto : ^Selector\nchange : ^Mutation\n");
    write(root / "a.strix", ":: Route ^Send\nto : ^Open\nchange : Spaces - 1\n");
    write(root / "depots/east.strix", "; east ^Site.Depot\nSpaces : 1\n");
    write(root / "types.strix", ":: Site.Depot _\nSpaces : ^Integer\n");
    write(root / "nested/strix.project", ":: Other ^Project\n");
    write(root / "nested/duplicate.strix", ":: Site.Depot _\n");
    write(root / ".hidden/unused.strix", "invalid");
    write(root / "ignore.txt", "invalid");

    const auto project = readProject(root);
    check(project.name == "Depot" && project.universe.size() == 2, "lost split universe");
    check(project.world.size() == 3, "incorrect world membership");
    check(project.world.front() == (root / "a.strix").string(), "unstable ordering");

    auto incomplete = openWorld({root.string()});
    const auto* missing = incomplete.rules().symbols.find("Open");
    check(missing && !missing->defined(), "missing selector was defined");

    write(root / "filters/open.strix", ":: Open ^Available\nis : ^Site.Depot\nwhere : Spaces > 0\n");
    auto ready = openWorld({root.string()});
    check(ready.find("Route") == std::vector<InstanceId>{{"east"}}, "new file did not resolve Open");
    ready.apply("Route", {"east"});
    check(ready.find("Route").empty(), "universe or selector changed meaning");
}

static void settings(const fs::path& root) {
    const auto file = root / projectFile;
    write(file, ":: Plain ^Project\n");
    write(root / "plain.strix", R"(:: Card _
    HP : ^Integer
:: Alive ^Filter
    is : ^Card
    where : HP > 0
:: Damage ^Action
    target : ^Alive
    change : HP - 1
; card ^Card
    HP : 1
)");
    auto plain = openWorld({root.string()});
    plain.apply("Damage", {"card"});
    check(plain.find("Alive").empty(), "native rules needed a Universe setting");

    write(file, ":: Plain ^Project\nUniverse : \"lost.strix\"\n");
    rejects([&] { readProject(root); }, file.string() + ":2: cannot find universe lost.strix");

    write(file, ":: Plain ^Project\nUniverse : \"a.strix\"\nUniverse : \"b.strix\"\n");
    rejects([&] { readProject(root); }, file.string() + ":3: expected only one Universe binding");

    write(file, ":: Plain ^Project\nUniverse : \".\"\n");
    rejects([&] { readProject(root); }, file.string() + ":2: the universe directory cannot contain the project root");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing examples directory");
        examples(argv[1]);

        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto root = fs::current_path() / ("project-test-" + std::to_string(stamp));
        check(fs::create_directory(root), "cannot create project test directory");

        membership(root / "depot");
        settings(root / "plain");
        fs::remove_all(root);
    });
}
