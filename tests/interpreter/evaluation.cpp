// Evaluate a supplied graph without parsing source, linking declarations or creating a World.
#include "check.hpp"
#include "interpreter/evaluation.hpp"

using namespace strix;

static expression::Function remaining() {
    using expression::Kind;

    expression::Function body;
    body.name = "Remaining";
    body.at = {"linked.strix", 1};
    body.output = "Integer";
    body.parameters = {{0, false, false}, {1, false, false}};
    body.nodes = {
        {body.at, "total", Kind::input, "total", {}, "Integer"},
        {body.at, "used", Kind::input, "used", {}, "Integer"},
        {body.at, "->", Kind::binary, "-", {0, 1}, "Integer"}
    };
    body.result = 2;
    return body;
}

int main() {
    return verify([] {
        const Functions functions{{"Remaining", remaining()}};
        const Catalog catalog;
        Symbols symbols;
        symbols.declareQuery("Remaining");

        const Evaluation view{functions, catalog, symbols};
        check(view.call("Remaining", {10, 4}) == Scalar{6}, "incorrect subtraction");
        check(view.call("Remaining", {5, 7}) == Scalar{-2}, "invocation reused a previous value");

        try {
            view.call("Remaining", {true, 4});
            throw std::runtime_error("accepted a Boolean in an integer slot");
        } catch (const Failure& error) {
            check(error.diagnostic.phase == Phase::runtime, "wrong diagnostic phase");
            check(error.diagnostic.type == "IncompatibleType", "wrong argument check");
        }
    });
}
