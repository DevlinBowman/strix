// Changing leading whitespace must never change a program. Exercise complete
// source files including maps, live input markers and nested alternatives.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"

#include <fstream>

using namespace strix;

static Document styled(const std::string& file, int mode) {
    std::ifstream input(file);
    check(input.good(), "missing " + file);
    std::ostringstream output;
    std::string line;
    std::size_t prefix = 0;
    while (std::getline(input, line)) {
        if (mode) line.erase(0, line.find_first_not_of(" \t"));
        if (mode == 2) output << (prefix++ % 2 ? "\t " : "      ");
        output << line << '\n';
    }
    return parse(output.str(), file);
}

static std::string snapshot(const std::string& root, int mode) {
    Document source;
    for (const auto* path : {"/functions/combat", "/functions/numbers", "/decks/types",
                             "/decks/catalog", "/decks/match"}) {
        const auto file = styled(root + path + ".strix", mode);
        source.insert(source.end(), file.begin(), file.end());
    }

    World world(compile(std::move(source)));
    std::ostringstream out;
    inspect(out, world);
    for (const auto& name : world.rules().order) inspect(out, world.rules(), name);
    out << command(world, {}, "Factorial 5").text;
    out << command(world, {}, "CanHurt guard1 runner1").text;
    return out.str();
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing examples");
        const auto canonical = snapshot(argv[1], 0);
        check(snapshot(argv[1], 1) == canonical, "flush-left program changed");
        check(snapshot(argv[1], 2) == canonical, "mixed tabs and spaces changed the program");

        World world(compile(parse(R"(:: Nested -> ^Integer
x : ^Integer
->
if : x < 0
then :
if : x < -5
then : -2
else : -1
else :
a : x + 1
-> a
:: Closed -> ^Integer
-> 0
)")));
        check(std::get<Number>(world.call("Nested", {-8})) == -2, "lost inner then");
        check(std::get<Number>(world.call("Nested", {-3})) == -1, "lost inner else");
        check(std::get<Number>(world.call("Nested", {1})) == 2, "lost outer else");
        check(std::get<Number>(world.call("Closed")) == 0, "lost declaration boundary");
    });
}
