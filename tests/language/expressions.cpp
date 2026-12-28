// Exercise pure functions with the language library alone. The same bindings
// and operators must work without game roles or a world.
#include "compiler/declarations/collect.hpp"
#include "compiler/expressions/functions.hpp"
#include "check.hpp"
#include "interpreter/evaluation.hpp"

using namespace strix;

static void arithmetic() {
    auto module = collect(parse(R"(:: Calc -> _
x : _
-> (x + 2) * 3 - 8 / 2 % 3

:: Signed ->
x : ^Integer
-> -x

:: Check -> ^Boolean
x : ^Integer
-> x >= 1 and x <= 4 or not (x != 8)

:: Divide -> ^Integer
x : ^Integer
y : ^Integer
-> x / y

:: Smaller -> ^Boolean
x : ^Integer
-> x < 0

:: Label -> ^String
-> "hello there"
)"));
    const auto catalog = Catalog::link(module);
    linkFunctions(module.functions, catalog, module.symbols);
    const Evaluation eval{module.functions, catalog, module.symbols};

    check(!module.symbols.find("Action"), "language unexpectedly needs Strata");
    check(module.functions.at("Calc").output == "Integer", "lost inferred result");
    check(module.functions.at("Signed").output == "Integer", "lost open shorthand");
    check(std::get<Number>(eval.call("Calc", {4})) == 17, "wrong precedence");
    check(std::get<Number>(eval.call("Signed", {6})) == -6, "negation");
    check(std::get<Number>(eval.call("Divide", {-7, 2})) == -3, "signed division");
    check(std::get<bool>(eval.call("Smaller", {-1})), "signed comparison");
    check(std::get<bool>(eval.call("Check", {4})), "inclusive bound");
    check(std::get<bool>(eval.call("Check", {8})), "and/or precedence");
    check(!std::get<bool>(eval.call("Check", {6})), "not and !=");
    check(std::get<std::string>(eval.call("Label", {})) == "hello there", "string result");

    rejects([&] { eval.call("Divide", {2, 0}); }, "test:16: division by zero");
    rejects([&] { eval.call("Divide", {INT32_MIN, -1}); }, "test:16: integer overflow");
    rejects([&] { eval.call("Signed", {INT32_MIN}); }, "test:7: integer overflow");
    rejects([&] { eval.call("Calc", {INT32_MAX}); }, "test:3: integer overflow");
    rejects([&] { eval.call("Calc", {false}); }, "test:2: Calc.x expected ^Integer, got ^Boolean");
    rejects([&] { eval.call("Calc", {}); }, "test:1: Calc expects 1 argument");
}

static void demand() {
    auto module = collect(parse(R"(:: Guard -> ^Boolean
n : ^Integer
-> n != 0 and quotient > 0
quotient : 10 / n

:: Either -> ^Boolean
n : ^Integer
-> n == 0 or 10 / n > 1

:: Choice -> ^Integer
n : ^Integer
-> answer + factor
answer :
if : n == 0
then : 0
else :
factor : 10 / n
-> factor
factor : 2
unused : 1 / 0

:: Cycle -> _
a : b
b : a
-> a

:: Forever -> ^Integer
-> Forever

:: Even -> ^Boolean
n : ^Integer
->
if : n == 0
then : true
else : Odd (n - 1)

:: Odd -> ^Boolean
n : ^Integer
-> not Even n

:: Once -> _
value : _
-> value

:: Both -> ^Integer
-> Once 2 + Once (Once 3)
)"));
    const auto catalog = Catalog::link(module);
    linkFunctions(module.functions, catalog, module.symbols);
    const Evaluation eval{module.functions, catalog, module.symbols};

    check(!std::get<bool>(eval.call("Guard", {0})), "evaluated right of false and");
    check(std::get<bool>(eval.call("Either", {0})), "evaluated right of true or");
    check(std::get<Number>(eval.call("Choice", {0})) == 2, "evaluated unused binding");
    check(std::get<Number>(eval.call("Choice", {2})) == 7, "scope escaped branch");
    check(std::get<bool>(eval.call("Even", {6})), "mutual recursion");
    check(!std::get<bool>(eval.call("Even", {7})), "argument frame leaked");
    check(std::get<Number>(eval.call("Both", {})) == 5, "nested application");
    check(std::get<bool>(eval.call("Once", {true})), "caller specialized open parameter");
    rejects([&] { eval.call("Cycle", {}); }, "test:23: cyclic binding Cycle.a");
    rejects([&] { eval.call("Forever", {}); }, "test:28: expression depth exceeded in Forever");
}

static void syntax() {
    const auto bad = [](const std::string& code) { collect(parse(code)); };
    rejects([&] { bad(":: F -> Boolean"); }, "test:1: expected -> ^Type or -> _");
    rejects([&] { bad(":: F -> _\nx : _\nx : 3\n-> x"); }, "test:3: duplicate binding x");
    rejects([&] { bad(":: F -> _\n-> 1\n-> 2"); }, "test:3: duplicate -> in F");
    rejects([&] { bad(":: F -> _\n->\nif : true\nthen : 1"); }, "test:2: expected else : in conditional");
    rejects([&] { bad(":: F -> _\n-> (5 + 2"); }, "test:2: expected )");
    rejects([&] { bad(":: F -> _\n-> 5 +"); }, "test:2: expected an expression");
    rejects([&] { bad(":: F -> _\n; id : ^Integer\n-> id"); },
            "test:2: a live input needs a definition or _");
}

int main() {
    return verify([] {
        arithmetic();
        demand();
        syntax();
    });
}
