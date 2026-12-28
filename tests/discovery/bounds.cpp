// Compare inferred intervals with the normal evaluator using only the
// language library. Opaque expressions may limit what can be proved.
#include "compiler/declarations/collect.hpp"
#include "compiler/expressions/functions.hpp"
#include "check.hpp"
#include "discovery/expressions/bounds.hpp"
#include "interpreter/evaluation.hpp"

using namespace strix;

static void comparisons() {
    for (const std::string op : {"<", "<=", "==", ">", ">=", "!="}) {
        for (const bool reversed : {false, true}) {
            const auto test = reversed ? "-2 " + op + " x.Count" : "x.Count " + op + " -2";
            auto module = collect(parse(":: Item _\nCount : ^Integer\n:: Test -> ^Boolean\n"
                                        "x : ^Item\n-> " + test));
            const auto catalog = Catalog::link(module);
            linkFunctions(module.functions, catalog, module.symbols);

            const auto& body = module.functions.at("Test");
            expression::Bounds range;
            const bool exact = expression::constrain(range, body, body.parameters[0].slot, "Count");
            check(exact == (op != "!="), "incorrect completeness for " + test);

            Instance subject{"Item", {}};
            const auto lookup = [&](const InstanceId&) -> const Instance& { return subject; };
            const Evaluation eval{module.functions, catalog, module.symbols, lookup};
            for (const Number n : {-3, -2, -1, 0, 1}) {
                subject.fields["Count"] = Scalar{n};
                const bool matches = std::get<bool>(eval.call("Test", {InstanceId{"item"}}));
                const bool inside = n >= range.lower && n <= range.upper;
                check(!matches || inside, "discarded a valid input for " + test);
                if (exact) check(matches == inside, "false proof for " + test);
            }
        }
    }
}

static void limits() {
    auto module = collect(parse(R"(:: Item _
Count : ^Integer
:: Range -> ^Boolean
x : ^Item
y : ^Item
-> -5 <= x.Count and x.Count < 3 and y.Count > 5
:: High -> ^Boolean
x : ^Item
-> x.Count > 2147483647
:: Low -> ^Boolean
x : ^Item
-> x.Count < -2147483648
:: Either -> ^Boolean
x : ^Item
-> x.Count < 1 or x.Count > 2
:: Shift -> ^Integer
x : ^Item
-> x.Count - 3
:: Variable -> ^Integer
x : ^Item
-> x.Count + x.Count
)"));
    const auto catalog = Catalog::link(module);
    linkFunctions(module.functions, catalog, module.symbols);

    const auto& range = module.functions.at("Range");
    expression::Bounds bounds;
    check(!expression::constrain(bounds, range, range.parameters[0].slot, "Count"), "merged subjects");
    check(bounds.lower == -5 && bounds.upper == 2, "incorrect conjunction");
    for (const auto& name : {"High", "Low"}) {
        expression::Bounds impossible;
        const auto& test = module.functions.at(name);
        expression::constrain(impossible, test, test.parameters[0].slot, "Count");
        check(impossible.empty(), "strict comparison overflow");
    }

    const auto& either = module.functions.at("Either");
    check(!expression::constrain(bounds, either, either.parameters[0].slot, "Count"), "assumed both branches");
    check(bounds.lower == -5 && bounds.upper == 2, "narrowed on a disjunction");

    const auto& shift = module.functions.at("Shift");
    const auto input = shift.parameters[0].slot;
    const auto after = expression::translated(bounds, shift, input, "Count");
    check(after && after->lower == -8 && after->upper == -1, "bad subtraction bounds");
    check(!expression::translated({}, shift, input, "Count"), "ignored potential overflow");

    const auto& variable = module.functions.at("Variable");
    check(!expression::translated(bounds, variable, variable.parameters[0].slot, "Count"),
          "invented a fixed amount");
}

int main() {
    return verify([] {
        comparisons();
        limits();
    });
}
