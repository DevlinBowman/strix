// Verify that inspection follows actual source sites, while the World retains only its declared data.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "inspection/annotations.hpp"
#include "language/universe/universe.hpp"

using namespace inspection_test;

static void expressions(const std::string& root) {
    World world(compile(readFiles({root + "/tests/fixtures/diagnostics/expressions.strix"})));
    const auto issue = world.rules().symbols.diagnostic("Broken");
    check(issue && issue->phase == Phase::discovery, "constant zero was missed");
    check(issue->origin.path == "Broken.result" && issue->origin.at.line == 4, "wrong expression");
    check(issue->operation == "/" && issue->type == "DivisionByZero", "lost operator");
    check(issue->message.path == "Strix.DivisionByZero.-Message", "missing native metadata");
    check(!world.rules().symbols.find("Strix.DivisionByZero"), "diagnostic entered symbol graph");
    check(!world.rules().catalog.knows("DivisionByZero"), "diagnostic became a model");
    check(world.instances().empty(), "diagnostic became a live object");

    const auto ask = [&](const std::string& line) { return command(world, {}, line).text; };
    includes(ask(":issues"), "@Broken.result");
    includes(ask("@Broken.result"), "amount / 0");
    includes(ask("@Strix.DivisionByZero"), "Cannot divide by zero");
    includes(ask("S.print @Strix.DivisionByZero.-Message"), "Cannot divide by zero");
    includes(ask("? %Integer"), "@Strix.DivisionByZero");
    includes(ask("@Strix.DivisionByZero.%Integer"), "true");

    try {
        world.call("Share", {12, 0});
        check(false, "runtime divide was accepted");
    } catch (const Failure& failure) {
        const auto& found = failure.diagnostic;
        check(found.phase == Phase::runtime && found.type == issue->type, "wrong runtime identity");
        check(found.origin.path == "Share.result" && found.origin.at.line == 11, "wrong call site");
        check(found.layer == Layer::strix && found.origin.layer == Layer::world, "lost owner");
    }
    check(world.call("Share", {12, 3}) == Scalar{4}, "failed call poisoned later evaluation");

    try {
        ask("S.math.round 12 0");
        check(false, "native divide was accepted");
    } catch (const Failure& failure) {
        const auto& found = failure.diagnostic;
        check(found.operation == "S.math.round", "lost actual standard operation");
        excludes(describe(found), "@<expression>");
    }
}

static void guards() {
    World world(compile(parse(R"(:: Guard -> ^Integer
    flag : ^Boolean
    ->
        if : flag
        then : 7
        else : 1 / 0

:: Safe -> ^Boolean
    -> false and 1 / 0 == 0

:: Overflow -> ^Integer
    -> 2147483647 + 1

:: Remainder -> ^Integer
    x : ^Integer
    -> x % (3 - 3)

:: First -> ^Integer
    + xs : ^Integer
    -> xs.0

:: Later -> ^Integer
    x : ^Integer
    -> Missing x
)")));
    const auto& symbols = world.rules().symbols;
    check(world.call("Guard", {true}) == Scalar{7}, "forced a guarded branch");
    check(world.call("Safe") == Scalar{false}, "forced the right side of and");
    check(symbols.diagnostic("Overflow")->type == "IntegerOverflow", "missed overflow");
    check(symbols.diagnostic("First")->type == "IndexOutOfBounds", "missed position zero");
    check(symbols.diagnostic("Remainder")->type == "DivisionByZero", "missed remainder");
    const auto absent = symbols.diagnostic("Later");
    check(absent && absent->origin.path == "Missing" && !absent->dependencies.empty(), "lost chain");

    world.extend(parse(":: Missing -> ^Integer\n    n : ^Integer\n    -> n"));
    check(world.call("Later", {5}) == Scalar{5}, "late definition did not resolve");
}

static void scopes() {
    const auto universe = std::make_shared<strata::Universe>(parse(R"(:: Helper -> ^Integer
    x : ^Integer
    -> x / 0
    - Message : "Universe message"
)", "universe"));
    World world(compile(parse(R"(:: Helper -> ^Integer
    x : ^Integer
    -> x / 0
    - Message : "World message"
)", "world"), universe));

    const auto a = universe->module().symbols.diagnostic("Helper");
    const auto b = world.rules().symbols.diagnostic("Helper");
    check(a && b && a->message.layer == Layer::universe && b->message.layer == Layer::world, "merged scopes");
    check(a->explanation == "Universe message" && b->explanation == "World message", "wrong message");
}

static void requirements(const std::string& root) {
    World world(compile(readFiles({root + "/tests/fixtures/discovery/sentry.strix"})));
    const auto finding = world.rules().symbols.diagnostic("Operative");
    check(finding && finding->required.size() == 2, "missing inferred requirements");
    includes(describe(*finding), "@Suppress.change");
    includes(describe(*finding), "@Mobilize.change");
    check(finding->dependencies.size() == 2, "missing references");

    world.apply("Recharge", {"tower"});
    world.extend(readFiles({root + "/tests/fixtures/discovery/operative.strix"}));
    check(!world.rules().symbols.diagnostic("Operative"), "stale undefined identity");
    check(get<Number>(world.instance({"tower"}).fields, "Charge") == 3, "lost independent change");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        expressions(argv[1]);
        requirements(argv[1]);
        guards();
        scopes();
    });
}
