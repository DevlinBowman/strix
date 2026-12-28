// Exercise the native modules together through expressions, session bindings and file output.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "standard/library.hpp"

using namespace inspection_test;

static void expect(World& world, const std::string& source, const std::string& expected) {
    const auto result = command(world, {}, source);
    check(result.text == expected, source + " gave " + result.text + " instead of " + expected);
}

static void refuse(World& world, const std::string& source, const std::string& message) {
    try {
        command(world, {}, source);
    } catch (const std::runtime_error& error) {
        includes(error.what(), message);
        return;
    }
    throw std::runtime_error("accepted " + source);
}

static void collections(World& world) {
    expect(world, "S.print S.collection.first hits", "3\n");
    expect(world, "^Strix.print ^Strix.collection.last hits", "2\n");
    expect(world, "S.print S.collection.at hits 3", "1\n");
    expect(world, "S.print S.collection.reverse hits", "2 | 1 | 2 | 3\n");
    expect(world, "S.print S.collection.sort hits", "1 | 2 | 2 | 3\n");
    expect(world, "S.print S.collection.unique hits", "3 | 2 | 1\n");
    expect(world, "S.print S.collection.slice hits 2 2", "2 | 1\n");
    expect(world, "S.print S.collection.append hits -8", "3 | 2 | 1 | 2 | -8\n");
    expect(world, "S.print hits", "3 | 2 | 1 | 2\n");
    expect(world, "S.collection.sort hits >> _ > 1 >> S.write _", "223");
    expect(world, "S.collection.unique hits ?count", "-> 3\n");
    expect(world, "S.print S.math.sum (S.collection.unique hits)", "6\n");
    expect(world, R"(S.print S.string.join (S.collection.reverse (S.string.split "a:b" ":")) "-")", "b-a\n");

    command(world, {}, "+ mixed : 1 | true | 1 | false");
    expect(world, "S.print S.collection.unique mixed", "1 | true | false\n");
    refuse(world, "S.collection.sort mixed", "common item type");
    refuse(world, "S.collection.at hits 0", "out of range");
    refuse(world, "S.collection.first (S.collection.slice hits 1 0)", "empty collection");
    refuse(world, "S.math.sum mixed", "expected ^Integer");
}

static void math(World& world) {
    expect(world, "S.math.abs -4", "-> 4\n");
    expect(world, "S.math.min 4 -5", "-> -5\n");
    expect(world, "S.math.max -4 -5", "-> -4\n");
    expect(world, "S.math.clamp -6 -4 3", "-> -4\n");
    expect(world, "S.math.round -5 2", "-> -3\n");
    expect(world, "S.math.round 4 -3", "-> -1\n");
    expect(world, "S.math.average hits", "-> 2\n");
    expect(world, "S.math.sum hits", "-> 8\n");
    command(world, {}, "numbers : 1 .. 4");
    expect(world, "S.math.average numbers", "-> 3\n");
    check(world.callValue("S.math.sum", {NumberList{1, 2, 3}}) == Value{Scalar{6}}, "host range");
    command(world, {}, "+ large : 2147483647 | 2147483647");
    expect(world, "S.math.average large", "-> 2147483647\n");
    refuse(world, "S.math.sum large", "integer overflow");
    refuse(world, "S.math.round 5 0", "division by zero");
    refuse(world, "S.math.abs -2147483648", "integer overflow");
    refuse(world, "S.math.clamp 2 4 1", "low <= high");
    refuse(world, "S.math.average (S.collection.slice hits 1 0)", "empty collection");
}

static void text(World& world) {
    expect(world, R"(S.print S.string.upper "café")", "CAFÉ\n");
    expect(world, R"(S.print S.string.lower "ÉCOLE")", "école\n");
    expect(world, R"(S.string.find "🌵rain" "ai")", "-> 3\n");
    expect(world, R"(S.string.find "🌵rain" "snow")", "-> 0\n");
    expect(world, R"(S.pattern.match "Ada 9" "[0-9]+")", "-> true\n");
    expect(world, R"*(S.pattern.capture "Ada:9" "([a-zA-Z]+):([0-9]+)" >> S.print _)*", "Ada\n9\n");
    expect(world, R"(S.pattern.matches "o🍏o" "" ?count)", "-> 4\n");
    expect(world, R"(S.pattern.matches "" "" ?count)", "-> 1\n");
    expect(world, R"(S.pattern.matches "red red" "red" >> S.write _)", "redred");
    expect(world, R"*(S.print S.pattern.substitute "a1 b2" "([a-z])([0-9])" "\\2\\1")*", "1a 2b\n");
    refuse(world, R"(S.pattern.match "bad" "[")", "invalid pattern");
    refuse(world, R"(S.pattern.substitute "bad" "a" "\\1")", "invalid replacement");
    refuse(world, R"(S.string.lower "\xff")", "valid UTF-8");
}

static void conversion(World& world) {
    expect(world, R"(S.convert.integer "-42")", "-> -42\n");
    expect(world, "S.convert.string true", "-> \"true\"\n");
    expect(world, R"(S.convert.boolean "false")", "-> false\n");
    expect(world, "S.convert.boolean 1", "-> true\n");
    expect(world, R"(S.write S.format "{{{}}}" 42)", "{42}");
    expect(world, R"(S.print S.format "{}/{}/{}/{}" hits)", "3/2/1/2\n");
    expect(world, R"(S.write "\x1b[1m")", "\\x1b[1m");
    refuse(world, "S.convert.boolean 2", "expected true");
    refuse(world, R"(S.convert.integer "4.5")", "32-bit integer");
    refuse(world, R"(S.format "{} {}" 1)", "too few values");
    refuse(world, R"(S.format "{}" hits)", "too many values");
    refuse(world, "S.write (S.print 5)", "inspection statement");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected Strix root");
        const auto program = compile(readFiles({std::string(argv[1]) + "/tests/fixtures/annotations/standard.strix"}));
        World world(program);
        const auto report = printStatements(world, program.output);
        includes(report.text, "Damage 8 points\nAverage hit 2\n");
        includes(report.text, "beyond, the, dunes, a, scout, calls, out, who's, there\n42\n1\n2\n3\n");

        collections(world);
        math(world);
        text(world);
        conversion(world);

        for (const auto& [name, operation] : library::operations()) {
            const auto full = "^Strix" + name.substr(1);
            check(library::find(full) == &operation, "duplicate native entry for " + name);
            includes(command(world, {}, "@" + name).text, library::signature(operation));
            check(!world.rules().catalog.knows(name), "library entry leaked into the World");
        }
    });
}
