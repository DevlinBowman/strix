// Enumerate one complete candidate at a time. Distinguish refusals from
// incomplete searches, broken rules and errors in the consumer itself.
#include "discovery/operations/match.hpp"
#include "discovery/operations/domain.hpp"

namespace strix::actions {
namespace {

std::optional<Invocation> preview(const World& world, const ActionRequest& input, const Rejected& reject,
                                  Projection scope) {
    try {
        return world.preview(input, scope);
    } catch (const Failure& failure) {
        const auto& type = failure.diagnostic.type;
        if (type != "UnsatisfiedRequirement" && type != "InvariantViolation") throw;

        if (reject) reject(input, failure);
        return {};
    }
}

struct Search {
    const Domain& options;
    const Accepted& accept;
    const Rejected& reject;
    Projection scope;
    bool found = false;

    Visit visit(const ActionRequest& input) {
        const auto result = preview(options.world, input, reject, scope);
        if (!result) return Visit::next;

        found = true;
        return accept ? accept(input, *result) : Visit::stop;
    }

    Visit fill(ActionRequest& input, std::size_t position) {
        if (position == options.arguments.size()) return visit(input);

        for (const auto& value : options.arguments[position]) {
            input.arguments.push_back(value);
            const auto next = fill(input, position + 1);
            input.arguments.pop_back();

            if (next != Visit::next) return next;
        }
        return Visit::next;
    }
};

} // namespace

bool Domain::visit(const Accepted& accept, const Rejected& reject, Projection scope) const {
    Search search{*this, accept, reject, scope};
    ActionRequest candidate{operation};
    candidate.arguments.reserve(arguments.size());
    for (const auto& subject : subjects) {
        candidate.subject = subject;
        if (search.fill(candidate, 0) == Visit::stop) break;
    }
    return search.found;
}

bool match(const World& world, const Pattern& pattern, const Accepted& accept, const Rejected& reject,
           Projection scope) {
    return domain(world, pattern).visit(accept, reject, scope);
}

} // namespace strix::actions
