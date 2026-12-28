// Execute identical source with two isolated catalogs. The Strix implementation
// receives only text, the requested name and its arguments, never a native guest function.
#include "compiler/declarations/collect.hpp"
#include "compiler/expressions/functions.hpp"
#include "application/project/project.hpp"
#include "check.hpp"
#include "interpreter/evaluation.hpp"

#include <fstream>
#include <utility>

using namespace strix;

namespace {

struct Linked {
    Module code;
    Catalog catalog;

    explicit Linked(Document source) : code(collect(std::move(source))), catalog(Catalog::link(code)) {
        linkFunctions(code.functions, catalog, code.symbols);
    }

    Evaluation view() const {
        return {code.functions, catalog, code.symbols};
    }
};

std::string text(const std::string& path) {
    std::ifstream input(path);
    check(input.good(), "missing " + path);

    std::ostringstream contents;
    contents << input.rdbuf();
    return contents.str();
}

struct Example {
    const Evaluation& interpreter;
    Linked native;
    Value program;

    Example(const Evaluation& interpreter, const std::string& source)
        : interpreter(interpreter), native(parse(source)), program(interpreter.callValue("ReadProgram", {source})) {
        const auto& rows = std::get<Ordered>(program);
        check(rows.size() == 2 && rows[0] == Scalar{"Program"}, "selfhost could not read the example");
    }

    Ordered run(const std::string& name, const Ordered& arguments) const {
        const auto result = interpreter.callValue("Evaluate", {program, name, arguments});
        return std::get<Ordered>(result);
    }

    void agree(const std::string& name, const Ordered& arguments, const Scalar& expected) const {
        const auto result = native.view().call(name, arguments);
        check(result == expected, "unexpected native value for " + name);

        const auto type = native.view().typeOf(result, {});
        check(run(name, arguments) == Ordered{type, result}, "selfhost disagrees on " + name);
    }

    void refuse(const std::string& name, const Ordered& arguments, const std::string& type) const {
        try {
            native.view().call(name, arguments);
        } catch (const Failure& failure) {
            check(failure.diagnostic.type == type, "unexpected native diagnostic for " + name);
            const auto result = run(name, arguments);
            check(result.size() == 2 && result[0] == Scalar{type}, "selfhost diagnostic differs for " + name);
            return;
        }

        throw std::runtime_error("native accepted " + name);
    }
};

void numbers(const Evaluation& interpreter, const std::string& root) {
    const auto source = text(root + "/tests/fixtures/functions/numbers.strix");
    const Example example(interpreter, source);
    check(!interpreter.functions.count("Factorial"), "guest leaked into the host catalog");

    example.agree("Max", {4, 9}, 9);
    example.agree("Max", {10, 5}, 10);
    example.agree("Double", {-7}, -14);
    example.agree("Factorial", {0}, 1);
    example.agree("Factorial", {12}, 479001600);
    example.agree("Factorial", {5}, 120);

    example.refuse("Double", {}, "InvalidArity");
    example.refuse("Max", {1, 2, 3}, "InvalidArity");
    example.refuse("Missing", {}, "Undefined");
}

void expressions(const Evaluation& interpreter, const std::string& root) {
    const Example example(interpreter, text(root + "/tests/selfhost/functions.strix"));
    example.agree("Interpret", {6}, 11);
    example.agree("Choice", {0}, 2);
    example.agree("Choice", {2}, 16);
    example.agree("IsNegative", {-1}, true);
    example.agree("IsNegative", {1}, false);
    example.agree("Quotient", {-4}, -4);
    example.agree("Countdown", {20}, 0);
    example.agree("Guard", {0, true}, true);
    example.agree("Guard", {0, false}, false);
    example.agree("Guard", {8, true}, false);
    example.agree("Message", {"Strix"}, "Strix runs");
    example.agree("Signed", {}, 1);

    example.refuse("Quotient", {0}, "DivisionByZero");
    example.refuse("Cycle", {}, "InvalidOperand");
    example.refuse("Guard", {1, 1}, "IncompatibleType");
}

// Interpret a real part of the reader as source in its own right.
void precedence(const Evaluation& interpreter, const std::string& root) {
    const Example reader(interpreter, text(root + "/selfhost/frontend/precedence.strix"));
    reader.agree("Precedence", {"*"}, 5);
    reader.agree("Precedence", {"-"}, 4);
    reader.agree("Precedence", {"<="}, 3);
    reader.agree("Precedence", {"and"}, 2);
    reader.agree("Precedence", {"or"}, 1);
    reader.agree("Precedence", {")"}, 0);
}

void boundaries(const Evaluation& interpreter) {
    const auto run = [&](const std::string& source) {
        return interpreter.callValue("Interpret", {source, std::string{"Run"}, Ordered{}});
    };

    check(run("// skip\r\n\t:: Run -> _\r\n -> 2 + 3 * 4\r\n") == Value{Ordered{"Integer", 14}}, "spacing");
    check(run(":: Run -> _\n-> 7 +") == Value{Ordered{"MalformedExpression", 2}}, "trailing operator");
    check(run(":: Run -> _\n-> (7 + 3") == Value{Ordered{"MalformedExpression", 2}}, "missing parenthesis");
    check(run(":: Run -> _\n-> 7 ? 3") == Value{Ordered{"MalformedExpression", 2}}, "lost unknown token");
    check(run(":: Run -> _\n->\n-> 1") == Value{Ordered{"Unbound", 2}}, "empty return");
    check(run(":: Run -> _\n->\nif : true\nelse : 1") == Value{Ordered{"InvalidDeclaration", 4}}, "missing then");
    check(run(":: Run -> _\n-> 1\n:: Run -> _\n-> 2") == Value{Ordered{"InvalidDeclaration", 3}}, "duplicate");
    check(run(":: Run -> _\n-> Divide 5") == Value{Ordered{"Undefined", "Divide"}}, "called a host helper");
    check(run(":: Run -> _\n-> Run") == Value{Ordered{"EvaluationLimit", "Run"}}, "unbounded recursion");
}

} // namespace

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        const std::string root = argv[1];
        const auto project = readProject(root + "/selfhost");
        const Linked implementation(readFiles(project.world));
        const auto interpreter = implementation.view();

        for (const auto& [name, body] : interpreter.functions) interpreter.symbols.require(name);

        numbers(interpreter, root);
        expressions(interpreter, root);
        precedence(interpreter, root);
        boundaries(interpreter);
    });
}
