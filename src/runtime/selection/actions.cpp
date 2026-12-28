// Admission precedes evaluation. Both preview and execution calculate the
// same proposal, and only the world can write it to a live instance.
#include "interpreter/evaluation.hpp"
#include "language/rules/rules.hpp"
#include "language/universe/universe.hpp"

#include <utility>

namespace strix {

// Optional policies can veto an eligible target. Only subjects that passed
// the entire selection reach this point.
bool Rulebook::permits(const std::string& name) const {
    const auto& guard = role(name).guard;
    if (guard.empty()) return true;

    const auto& type = declarations.at(name).parent;
    return std::get<bool>(universe->invoke(type, guard, {true}));
}

std::vector<strata::Proposal> Rulebook::proposal(const std::string& name, const InstanceId& id,
                                                 const Evaluation& evaluation,
                                                 const std::vector<Scalar>& arguments) const {
    std::vector<Scalar> inputs{id};
    inputs.insert(inputs.end(), arguments.begin(), arguments.end());

    const auto& subject = evaluation.lookup(id);
    const auto& policy = role(name).result;
    std::vector<strata::Proposal> writes;
    for (auto& value : evaluation.mutations(clauses.at(name), inputs)) {
        const auto* stored = subject.find(value.field);
        const auto* current = stored ? std::get_if<Scalar>(stored) : nullptr;
        if (!current) {
            const auto path = id.name + "." + value.field;
            throw runtimeFailure("Unbound", "expected one stored value at " + path, path);
        }
        if (current->index() != value.proposed.index()) {
            throw runtimeFailure("IncompatibleType", "incompatible assignment to " + value.field,
                                 name + "." + role(name).expression);
        }

        auto after = value.proposed;
        if (!policy.empty()) after = universe->invoke(declaration(name).parent, policy, {*current, value.proposed});
        writes.push_back({value.field, *current, value.proposed, std::move(after), std::move(value.reads)});
    }
    return writes;
}

} // namespace strix
