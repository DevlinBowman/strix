// Check that each step sees its predecessors while only a complete
// sequence can publish changes to the caller's World.
#include "check.hpp"
#include "compiler/compile.hpp"
#include "runtime/operations/sequence.hpp"

using namespace strix;

static void observe(World world) {
    const InstanceId ada{"Ada"};
    const InstanceId bea{"Bea"};
    const ActionRequest hit{{"Hit"}, ada};
    const ActionRequest heal{{"Heal"}, ada};
    const ActionRequest recover{{"Heal"}, bea};
    const std::vector<ActionRequest> steps{hit, heal, recover};

    std::vector<Number> health;
    const auto preview = actions::sequence(world, steps, Execution::preview, [&](World view, const Invocation& step) {
        check(step.mode == Execution::preview, "observer saw a committed effect");
        check(!world.instance(ada).changed(), "step affected the live World");
        health.push_back(get<Number>(view.instance(ada).fields, "Life"));

        // An observer receives its own copy, including when the next step
        // will target the same player.
        view.apply("Hit", ada);
    });
    check(health == std::vector<Number>{5, 10, 10}, "lost a projected state");
    check(preview.size() == steps.size(), "missing step evidence");
    check(std::holds_alternative<Preview>(preview.back().result.effect), "lost the last preview");
    check(world.matches("Wounded", bea), "preview healed Bea");

    rejects([&] {
        actions::sequence(world, {hit, recover, recover}, Execution::apply);
    }, "Bea not Wounded");
    check(!world.instance(ada).changed() && !world.instance(bea).changed(), "refusal leaked earlier steps");

    const auto results = actions::sequence(world, steps, Execution::apply);
    check(results.size() == preview.size(), "lost an application");
    for (std::size_t index = 0; index < results.size(); ++index) {
        const auto& step = results[index];
        check(step.mode == Execution::apply, "lost publication context");
        check(step.result.operation.name == steps[index].operation.name, "reordered operations");

        const auto& change = std::get<Change>(step.result.effect);
        check(change.admission.subject == steps[index].subject, "lost the selected subject");
    }

    check(world.find("Wounded").empty(), "missed a recovery");
    check(!world.instance(ada).changed() && world.instance(bea).changed(), "wrong final state");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing fixture root");
        observe(World(compile(duelFixture(argv[1]))));
    });
}
