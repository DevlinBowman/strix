// Verify that the compiler can link a complete rulebook and check actions without a live World.
#include "check.hpp"
#include "compiler/compile.hpp"
#include "language/universe/universe.hpp"

using namespace strix;

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected project root");
        const auto program = compile(duelFixture(argv[1]));
        const auto& rules = *program.rules;
        check(program.opening.size() == 2, "lost deferred player openings");
        check(rules.roles().count("Action") && rules.roles().count("Filter"), "missing native roles");

        const auto path = rules.selection("Heal");
        check(path.model == "Player" && path.action == "Heal", "incorrect action subject");
        check(path.filters == std::vector<std::string>{"Alive", "Wounded"}, "missing membership chain");

        const auto& action = rules.clauses.at("Heal");
        check(action.mutations.size() == 1, "expected one linked mutation");
        const auto& field = action.nodes.at(action.mutations.front().destination);
        check(field.text == "Life" && field.type == "Integer", "untyped mutation destination");

        const auto& function = rules.functions.at("RemainingLife");
        const auto& input = function.parameters.front();
        check(input.membership == "Alive", "lost the live input requirement");
        check(function.nodes.at(input.slot).type == "Player", "lost the membership schema");
    });
}
