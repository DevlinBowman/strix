// Infer the link types guaranteed by all the ancestors of a membership.
#include "language/rules/rules.hpp"

namespace strix {

// Keep guarantees attached to the classification that establishes them.
// A more general input may still lack every one of these links.
std::map<std::string, std::string> Rulebook::relationshipTypes(const std::string& membership) const {
    std::map<std::string, std::string> types;
    if (!performs(membership, strata::Effect::membership) || peerGroup(membership)) return types;
    if (!symbols.problem(membership).empty()) return types;

    for (const auto& name : lineage(membership)) {
        if (!hasClause(name)) continue;
        for (const auto& field : declaration(name).bindings) {
            if (field.arrow.empty()) continue;

            const auto type = field.value.substr(1);
            const auto [prior, fresh] = types.emplace(field.key, type);
            if (fresh || catalog.is(prior->second, type)) continue;
            if (!catalog.is(type, prior->second)) field.at.fail("conflicting type for " + field.key);

            prior->second = type;
        }
    }
    return types;
}

} // namespace strix
