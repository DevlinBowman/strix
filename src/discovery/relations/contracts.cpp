// A rule contributes its subject selector and explicit participants.
// Ordinary declarations and function contracts need no World to read them.
#include "discovery/relations/traversal.hpp"
#include "interpreter/relations/contracts.hpp"

namespace strix::relations {

Facts Traversal::contracts(const Reference& source) const {
    const auto& name = source.name;
    const auto& rules = world.rules();
    if (source.layer != Layer::world || view.provided(source) || !rules.hasClause(name)) {
        return Reader::contracts(source);
    }

    rules.symbols.require(name);
    const auto& role = rules.role(name);
    Contract contract{source, Layer::world};
    for (const auto& selector : rules.selectors(name)) contract.add(role.subject, selector);

    if (role.effect == strata::Effect::update) contract.parameters(rules.clauses.at(name), 1);
    for (const auto& [key, type] : rules.relationshipTypes(name)) contract.add(key, type);
    return std::move(contract.rows);
}

} // namespace strix::relations
