// Resolve each step in a private World and retain the evidence of a preview.
// Successful application publishes all steps together.
#pragma once

#include "runtime/world.hpp"

namespace strix {

class Batch {
public:
    using Visit = std::function<void(Batch&, const Scalar&)>;

    template<class Run>
    static std::size_t run(World& world, Execution mode, Run perform) {
        Batch staged(world, mode);
        const auto count = perform(staged);
        if (mode == Execution::apply && count) world = std::move(staged.state);

        return count;
    }

    static std::size_t each(World& world, const Request& source, Execution mode, const Visit& visit);

    World state;

    Invocation step(const ActionRequest& input) {
        return state.advance(input, mode);
    }

private:
    friend class World;
    Batch(const World& world, Execution mode) : state(world), mode(mode) {}
    Execution mode;
};

} // namespace strix
