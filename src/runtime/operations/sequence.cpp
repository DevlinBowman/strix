// A supplied request is always checked again in the state reached by its
// predecessors. The same staging boundary protects ordinary Strix iteration.
#include "runtime/operations/sequence.hpp"
#include "runtime/subjects/batch.hpp"

namespace strix::actions {

std::vector<Invocation> sequence(World& world, const std::vector<ActionRequest>& steps,
                                 Execution mode, const After& after) {
    std::vector<Invocation> results;
    results.reserve(steps.size());
    Batch::run(world, mode, [&](Batch& staged) {
        for (const auto& step : steps) {
            auto& result = results.emplace_back(staged.step(step));
            result.mode = Execution::preview;
            if (after) after(staged.state, result);
        }
        return results.size();
    });

    for (auto& result : results) result.mode = mode;
    return results;
}

} // namespace strix::actions
