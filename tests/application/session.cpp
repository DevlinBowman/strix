// Exercise source, direct requests and effects without linking the terminal or any prompt code.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "application/session/session.hpp"

using namespace strix;
using session::submit;

static Value answer(World& world, const std::string& text) {
    auto result = submit(world, text);
    return std::get<session::Answer>(result).value;
}

static void parity() {
    const std::string model = R"(
+ items : 2 | 4 | 8
x : 6
:: Twice -> ^Integer
    n : ^Integer
    -> n * 2
)";
    World session(compile(parse(model)));
    for (const std::string text : {"x - 1", "-x", "-1", "@items.-1", "items.(#items - 1)",
                                   "Twice (x - 1) + 4", "1 + 2 * 3", "true and not false",
                                   "S.math.sum items.1..-2", "items + +(items)", "x % 4",
                                   R"("a: " + ">>")", "1 .. 3 >> _ > 1", "items ?count"}) {
        auto sourceText = model;
        sourceText.insert(model.find("::"), "saved : " + text + "\nS.print " + text + "\n");
        const auto program = compile(parse(sourceText));
        World source(program);
        const auto expected = source.resolve("saved").contents("saved");
        const auto output = session::output(source, program.output);
        check(output.size() == 1 && output.front().value == expected, "file output differs for " + text);
        check(answer(session, text) == expected, "direct read differs for " + text);

        submit(session, "saved : " + text);
        check(session.resolve("saved").contents("saved") == expected, "binding differs for " + text);
        auto result = submit(session, "S.print " + text);
        check(std::get<session::Outputs>(result).at(0).value == expected, "output differs for " + text);
    }
}

static void actions() {
    World world(compile(parse("")));
    submit(world, R"(:: Unit _
    HP : ^Integer
; Ada ^Unit
    HP : 12
    - Reason : "test"
    % Leader
:: Hit ^Action
    target : ^Unit
    n : ^Integer
    change : HP - n
)");
    submit(world, "+ targets : @Ada");
    submit(world, "+ hits : 1 | 2");
    const std::string command = "Hit targets.(#targets - 0) (hits.-1 + 1)";
    submit(world, command, Execution::preview);
    check(answer(world, "Ada.HP") == Value{Scalar{12}}, "preview published a write");

    submit(world, command);
    submit(world, "hits >> Hit Ada (_ + 1)");
    check(answer(world, "Ada.HP") == Value{Scalar{4}}, "incorrect action operands");
    check(answer(world, "@Ada.-Reason") == Value{Scalar{std::string("test")}}, "lost annotation");
    check(answer(world, "? %Leader ?count") == Value{Scalar{1}}, "lost tag");
    check(world.instance({"Ada"}).fields.size() == 1, "published inspection data");
}

template<class Run>
static Diagnostic failure(Run run) {
    try {
        run();
    } catch (const Failure& error) {
        return error.diagnostic;
    }
    throw std::runtime_error("expected a diagnostic");
}

static void diagnostics() {
    World world(compile(parse("+ items : 1 | 2")));
    for (const std::string text : {"@items.-3", "1 / 0", "1 + true", "+(1 | )"}) {
        const auto direct = failure([&] { submit(world, text); });
        const auto bound = failure([&] { submit(world, "saved : " + text); });
        const auto printed = failure([&] { submit(world, "S.print " + text); });
        const auto source = failure([&] {
            session::load(world, parse("extra : 3\nS.print " + text));
        });

        for (const auto* other : {&bound, &printed, &source}) {
            check(other->type == direct.type && other->phase == direct.phase &&
                  other->layer == direct.layer && other->detail == direct.detail,
                  "different diagnostic for " + text);
        }
        check(!world.bound("extra") && !world.bound("saved"), "failed request changed bindings");
    }
}

static void capture() {
    World world(compile(parse("")));
    unsigned reads = 0;
    const Providers providers{{"example", [&](const std::string&, const Source&) -> ExternalValue {
        ++reads;
        return std::string("x: >>");
    }}};
    const auto result = submit(world, "$example.key + $example.key", Execution::apply, providers);
    check(reads == 1, "captured an operand twice");
    const auto& value = std::get<session::Answer>(result).value;
    check(value == Value{Scalar{std::string("x: >>x: >>")}}, "interpreted captured text");
}

int main() {
    return verify([] {
        parity();
        actions();
        capture();
        diagnostics();
    });
}
