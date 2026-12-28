// Verify that count and positional reads compose across authored functions, expressions
// and requests, preserving each source's type, order and identity.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void expect(World& world, const std::string& line, const std::string& expected) {
    const auto answer = command(world, {}, line);
    check(answer.text == expected + "\n", line + " gave " + answer.text);
}

static void invalid(World& world, const std::string& line, const std::string& diagnostic) {
    try {
        command(world, {}, line);
    } catch (const std::runtime_error& error) {
        includes(error.what(), diagnostic);
        return;
    }

    throw std::runtime_error("accepted " + line);
}

static void example(const std::string& root) {
    const auto program = compile(readFiles({root + "/tests/fixtures/annotations/positions.strix"}));
    World world(program);
    const auto report = printStatements(world, program.output);
    check(report.text == "Beyond\n3\n1\n6\n1\n2\n3\n", "unexpected file output " + report.text);

    expect(world, "Last hits", "-> 1");
    expect(world, "Total hits", "-> 6");
    expect(world, "Total @hits.(1 .. 1)", "-> 3");

    command(world, {}, "+ items : 10 | 20 | 30 | 40");
    expect(world, "items.-1", "-> 40");
    expect(world, "S.print items.(1 .. -2)", "10 | 20 | 30");
    expect(world, "Total items", "-> 100");
    expect(world, "S.print items.-1 + Total items.1..-2", "100");
    expect(world, "items.-1 - 1", "-> 39");
    expect(world, "items.-1..-3 >> S.print _", "40\n30\n20");

    expect(world, "@hits.-1", "-> 1");
    expect(world, "@hits.-3", "-> 3");
    expect(world, "S.print @hits.-1 - 1", "0");
    expect(world, "@hits.(-1 .. 1) >> S.print _", "1\n2\n3");
    expect(world, "Total @hits.(1 .. 0)", "-> 0");
    expect(world, "S.print #arrival", "52");
    expect(world, "S.print arrival ?count", "52");
    expect(world, "S.print @arrival.(#arrival - 1)", "\"");
}

static void values() {
    World world(compile(parse(R"(
# This is a comment.
+ xs : 4 | 7 | 4
+ empty :
i : 2
text : "a🌵éz"
tail : @xs.(i .. #xs)
last : @text.(#text)
numbers : 1 .. 6
back : text.-3
:: Prefix -> ^String
    x : ^String
    -> @x.(1 .. #x - 1)
:: Size -> ^Integer
    values : _
    -> values ?count
)")));
    expect(world, "#xs", "-> 3");
    expect(world, "#numbers", "-> 6");
    expect(world, "#empty", "-> 0");
    expect(world, "#(xs >> _ > 4)", "-> 1");
    expect(world, "#(1 .. 5)", "-> 5");
    expect(world, "#(-1 .. 1)", "-> 3");
    expect(world, "S.print #@xs.(1 .. #xs - 1)", "2");
    expect(world, "S.print #(^Strix.collection.reverse xs)", "3");
    expect(world, "Size xs", "-> 3");
    expect(world, "@numbers.(i + 1)", "-> 3");
    expect(world, "@xs.1", "-> 4");
    expect(world, "@xs.-2", "-> 7");
    expect(world, "@xs.(-i)", "-> 7");
    expect(world, "S.print @xs.-2..-1", "7 | 4");
    expect(world, "S.print @xs.(1 .. -2)", "4 | 7");
    expect(world, "@numbers.-1", "-> 6");
    expect(world, "S.print @xs.(i)", "7");
    expect(world, "S.print @xs.(#xs .. i)", "4 | 7");
    expect(world, "S.print @xs.1..2", "4 | 7");
    expect(world, "S.print tail", "7 | 4");
    expect(world, "S.print #@xs.(1..1)", "1");
    expect(world, "@xs.(1 .. 2) >> S.print _", "4\n7");
    expect(world, "S.print S.math.sum @xs.(2 .. 3)", "11");
    expect(world, "S.print xs", "4 | 7 | 4");

    expect(world, "S.print back", "🌵");
    expect(world, "text.(-i)", "-> \"é\"");
    expect(world, "#xs.(1 .. -2)", "-> 2");
    expect(world, "#text", "-> 4");
    expect(world, "S.print #\"a🌵\"", "2");
    expect(world, "S.print #\"\"", "0");
    expect(world, "S.print last", "z");
    expect(world, "@text.2", "-> \"🌵\"");
    expect(world, "S.print @text.(4 .. 1)", "zé🌵a");
    expect(world, "S.print @text.(2 .. 2)", "🌵");
    expect(world, "S.print Prefix text", "a🌵é");
    expect(world, "S.print Prefix \"a\"", "");
    expect(world, "S.print #@text.(2 .. 4)", "3");
    expect(world, "S.print #\"#..:\"", "4");

    invalid(world, "xs.-4", "out of range");
    invalid(world, "empty.-1", "empty collection");
    invalid(world, "@xs.0", "out of range");
    invalid(world, "@empty.1", "empty collection");
    invalid(world, "@xs.(1 .. 4)", "out of range");
    invalid(world, "@text.5", "out of range");
    expect(world, "@text.(-1)", "-> \"z\"");
    expect(world, "@text.-3", "-> \"🌵\"");
    expect(world, "S.print @text.(-1 .. -3)", "zé🌵");
    invalid(world, "@text.-5", "out of range");
    invalid(world, "@xs.-4", "out of range");
    invalid(world, "@xs.-2147483648", "out of range");
    invalid(world, "@empty.-1", "empty collection");
    invalid(world, "@xs.(true)", "expected ^Integer");
    invalid(world, "@xs.(2", "expected )");
    invalid(world, "#i", "expected a string or ordered collection");
    invalid(world, "S.print #\"\\xff\"", "valid UTF-8");
}

static void live(const std::string& root) {
    World world(compile(readFiles({root + "/tests/fixtures/annotations/encounter.strix"})));
    expect(world, "#@South.Hits", "-> 3");
    expect(world, "#^Player", "-> 2");
    expect(world, "#(^Player >> _.Life > 10)", "-> 1");
    expect(world, "@party.1.Life", "-> 10");
    expect(world, "party.-2.Life", "-> 12");
    expect(world, "South.Hits.-1", "-> 1");
    expect(world, "@party.-2.Life", "-> 12");
    expect(world, "@South.Hits.-1", "-> 1");
    expect(world, "@South.-CurrentLife", "-> 10");
    expect(world, "@party.(#party).Hits.2", "-> 2");
    expect(world, "S.print @South.Description.(1 .. 6)", "Beyond");

    command(world, {}, "Damage @party.-2 @South.Hits.-2");
    expect(world, "@party.2.Life", "-> 10");
    command(world, {}, "Damage South #@South.Hits");
    expect(world, "@party.1.Life", "-> 7");
    command(world, {}, "@South.Hits.(1 .. 2) >> Damage South _");
    expect(world, "@party.1.Life", "-> 2");
    command(world, {}, "Damage party.-2 South.Hits.-1");
    expect(world, "party.-2.Life", "-> 9");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected Strix root");
        example(argv[1]);
        values();
        live(argv[1]);
    });
}
