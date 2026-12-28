// Exercise ordered actions on a small World of counters. Each
// child keeps its own contract and all writes belong to one parent result.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "application/session/session.hpp"

using namespace strix;

static World counters() {
    return World(compile(parse(R"(:: Counter _
    Count : ^Integer
:: Nonnegative ^Invariant
    is : ^Counter
    where : Count >= 0
:: Positive ? ^Counter and _.Count > 0
:: Add ^Action
    target : ^Counter
    amount : ^Integer
    change : Count + amount
:: Take ^Action
    target : ^Positive
    change : Count - 1
:: Halve ^Action
    target : ^Counter
    divisor : ^Integer
    change : Count = Count / divisor
:: Twice ^Action
    target : ^Counter
    + change :
        [Add target 2]
        [Add target target.Count]
:: Spend ^Action
    target : ^Counter
    + change :
        [Twice target]
        [Take target]
:: TryBoth ^Action
    target : ^Counter
    + change :
        S.attempt [Take target]
        S.first +([Take target] | [Add target 3])
:: Protected ^Action
    target : ^Counter
    + change :
        [Add target 1]
        S.attempt [Add target -5]
:: Broken ^Action
    target : ^Counter
    divisor : ^Integer
    + change :
        [Add target 1]
        S.attempt [Halve target divisor]
:: Repeat ^Action
    target : ^Counter
    + change :
        [Repeat target]
:: Use ^Action
    target : ^Counter
    child : ^Application
    + change :
        child
:: MakeAddition -> ^Application
    ; counter : ^Counter
    amount : ^Integer
    -> [Add counter amount]
:: Debits -> + ^Application
    ; counter : ^Counter
    -> +([Take counter] | [Take counter])
:: PayBoth ^Action
    target : ^Counter
    + change :
        Debits target
:: PayAvailable ^Action
    target : ^Counter
    + change :
        S.attempt Debits target
        [Add target 2]
:: Measured -> + ^Application
    ; counter : ^Counter
    -> +([Add counter counter.Count] | [Add counter counter.Count])
:: Quote ^Action
    target : ^Counter
    + change :
        Measured target
        [Add target target.Count]
; a ^Counter
    Count : 0
; b ^Counter
    Count : 1
)")));
}

static void fails(World& world, const std::string& text, const std::string& type) {
    try {
        session::submit(world, text);
    } catch (const Failure& failure) {
        check(failure.diagnostic.type == type, text + " returned " + failure.diagnostic.type);
        return;
    }
    throw std::runtime_error("expected an error for " + text);
}

static void ordered(World world) {
    const auto read = [&](const std::string& text) { return world.answer(request(text)); };
    check(read("[Twice @a] => @a.Count") == Value{4}, "second child used the old Count");
    check(read("[Spend @a] => @a.Count") == Value{3}, "nested child failed to see a new membership");
    check(read("[Spend @a] => ? @Positive.is -> @a") == Value{true}, "stale relationship inside preview");
    check(read("a.Count") == Value{0}, "projected writes escaped");

    const auto forecast = world.preview("Spend", {"a"});
    const auto& first = forecast.change.composition->attempts.front();
    check(first.row == 1 && spelling(first.request) == "[Twice @a]", "lost the nested request");
    const auto& nested = std::get<Preview>(std::get<Invocation>(first.outcome).result.effect);
    check(nested.change.composition->attempts.size() == 2, "lost nested evidence");

    world.apply("Spend", {"a"});
    check(read("a.Count") == Value{3}, "direct execution disagreed with preview");
    session::submit(world, "child : MakeAddition @a 4");
    session::submit(world, "! [Use @a child]");
    check(read("a.Count") == Value{7}, "an authored parameter lost its specified action");
}

static void acceptance(World world) {
    const auto result = world.apply("TryBoth", {"a"});
    const auto& attempts = result.composition->attempts;
    check(attempts.size() == 3, "missing failed alternatives");
    check(std::holds_alternative<Diagnostic>(attempts[0].outcome), "lost optional refusal");
    check(std::holds_alternative<Diagnostic>(attempts[1].outcome), "lost first alternative");
    check(world.answer(request("a.Count")) == Value{3}, "wrong alternative succeeded");

    const auto one = world.apply("TryBoth", {"a"});
    check(one.composition->attempts.size() == 2, "executed an alternative after success");
    check(world.answer(request("a.Count")) == Value{1}, "choices leaked writes");
}

static void computedSteps(World world) {
    fails(world, "! [PayBoth @b]", "UnsatisfiedRequirement");
    check(world.answer(request("b.Count")) == Value{1}, "published only the first debit");

    const auto answer = world.answer(request("[Quote @b] => @b.Count"));
    check(answer == Value{6}, "a computed list was rebuilt after its first child");
    check(world.answer(request("b.Count")) == Value{1}, "a computed preview escaped");

    const auto some = world.apply("PayAvailable", {"b"});
    const auto& attempts = some.composition->attempts;
    check(attempts.size() == 3, "lost an application in a computed row");
    check(attempts[0].row == 1 && attempts[1].row == 1 && attempts[2].row == 2, "incorrect source row");
    check(std::holds_alternative<Diagnostic>(attempts[1].outcome), "lost a refused child");
    check(world.answer(request("b.Count")) == Value{2}, "optional list abandoned the following row");
    world.apply("PayBoth", {"b"});
    check(world.answer(request("b.Count")) == Value{0}, "lost a repeated application");
}

static void invalid(World world) {
    fails(world, "! [Protected @a]", "InvariantViolation");
    fails(world, "! [Broken @a 0]", "DivisionByZero");
    fails(world, "? [Add @a _]", "Indeterminate");
    fails(world, "! [Add @a _]", "Indeterminate");
    fails(world, "? [Add @a]", "InvalidArity");
    fails(world, "! [Repeat @a]", "EvaluationLimit");
    fails(world, "S.print ! [Add @a 3]", "MalformedExpression");
    fails(world, "bad : ! [Add @a 3]", "MalformedExpression");
    check(world.answer(request("a.Count")) == Value{0}, "a failed action changed the counter");
    check(!world.bound("bad"), "failed binding was installed");
}

int main() {
    return verify([] {
        const auto world = counters();
        ordered(world);
        acceptance(world);
        computedSteps(world);
        invalid(world);
    });
}
