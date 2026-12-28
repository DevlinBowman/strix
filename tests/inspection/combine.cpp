// Exercise + through the same declarations, requests and state used by authored Strix.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void expect(World& world, const std::string& expression, const std::string& expected) {
    const auto result = command(world, {}, "S.print " + expression);
    check(result.text == expected + "\n", expression + " gave " + result.text);
}

static void example(const std::string& root) {
    const auto program = compile(readFiles({root + "/tests/fixtures/annotations/combine.strix"}));
    World world(program);
    const auto report = printStatements(world, program.output);
    check(report.text == "1 | 2 | 3 | 4\n1 | 2 | +(3 | 4)\n+(1 | 2) | +(3 | 4)\n4\n2\nBeyond the dunes\n",
          "unexpected example output " + report.text);

    includes(command(world, {}, "a + b").text, "1 | 2 | 3 | 4");
    includes(command(world, {}, "+(a | b)").text, "+(1 | 2) | +(3 | 4)");
    expect(world, "(a + b).2..-2", "2 | 3");
    expect(world, "a + b + 4", "1 | 2 | 3 | 4 | 4");
    expect(world, "a + +()", "1 | 2");
    expect(world, "a + +(+())", "1 | 2 | +()");
    expect(world, "#+()", "0");
    expect(world, "#(a + +(b))", "3");
    expect(world, "a", "1 | 2");
    expect(world, "b", "3 | 4");

    expect(world, "+(a | b).1 + 3", "1 | 2 | 3");
    expect(world, "groups >> _.-1 > 2", "+(3 | 4)");
    expect(world, "S.collection.first groups", "1 | 2");
    expect(world, "S.math.sum +(1 | 2)", "3");
    expect(world, "groups >> S.print _", "+(1 | 2)\n+(3 | 4)");

    command(world, {}, R"(+ more : 2+3 | "a|" + "b" | +(a | b))");
    expect(world, "more", R"(5 | "a|b" | +(+(1 | 2) | +(3 | 4)))");
    expect(world, "more.-1.1.-1", "2");
    expect(world, "1 + 2 * 3", "7");
    expect(world, R"("🌵" + "é")", "🌵é");
}

static void invalid(World& world, const std::string& expression, const std::string& type) {
    try {
        command(world, {}, "S.print " + expression);
    } catch (const Failure& failure) {
        check(failure.diagnostic.type == type, failure.what());
        return;
    }
    throw std::runtime_error("accepted " + expression);
}

static void functions() {
    World world(compile(parse(R"(
+ xs : 1 | 2
:: Combine -> _
    x : _
    y : _
    -> x + y

:: Pair -> + _
    + left : _
    + right : _
    + both : left | right
    -> both

:: Append -> + ^Integer
    + numbers : ^Integer
    -> numbers + 3
)")));
    expect(world, "Combine 3 4", "7");
    expect(world, R"(Combine "a" "b")", "ab");
    expect(world, "Combine xs xs", "1 | 2 | 1 | 2");
    expect(world, "Pair xs xs", "+(1 | 2) | +(1 | 2)");
    expect(world, "Append xs", "1 | 2 | 3");

    invalid(world, "1 + xs", "IncompatibleType");
    invalid(world, R"("a" + 1)", "IncompatibleType");
    invalid(world, "+(1 | )", "MalformedExpression");
    invalid(world, "Append +(xs)", "IncompatibleType");
}

static void state() {
    const auto model = parse(R"(
:: Unit _
    + Rows : +(1 | 2) | +()

:: Extend -> _
    ; target : ^Unit
    -> target.Rows + 5
)");
    World world(compile(model));
    world.extend(parse("; a ^Unit\n+ Rows : +(1 | 2) | +() | +(@a)"));
    command(world, {}, "+ snapshots : @a.Rows | @a.Rows");
    expect(world, "snapshots.2.1.-1", "2");
    expect(world, "@a.Rows.1.-1", "2");
    expect(world, "#@a.Rows.2", "0");
    expect(world, "#(Extend @a)", "4");

    World restored(compile(model));
    restored.extend(parse(command(world, {}, ":state").text));
    expect(restored, "@a.Rows.3.1.Rows.1.1", "1");
    rejects([] { compile(parse(":: A _\n+ N : ^Integer\n:: B ^A\n+ N : +(1)")); },
            "test:4: expected ^Integer, got an ordered value");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected Strix root");
        example(argv[1]);
        functions();
        state();
    });
}
