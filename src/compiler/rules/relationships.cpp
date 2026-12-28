// Link the types guaranteed by a classification before reading any individual.
#include "compiler/rules/link.hpp"

namespace strix::compiler {

void linkRelationshipRequirements(Rulebook& rules) {
    for (const auto& [name, base] : rules.subjectModels) {
        const auto& item = rules.declaration(name);
        for (const auto& field : item.bindings) {
            if (field.arrow.empty()) continue;
            if (!rules.performs(name, strata::Effect::membership) || rules.peerGroup(name)) {
                field.at.fail("expected a single membership for " + field.key);
            }

            const auto type = field.value.substr(1);
            if (rules.symbols.problem(type).empty() && !rules.catalog.instantiable(type)) {
                field.at.fail("expected a live destination type at " + field.key);
            }
            rules.catalog.observeRelationship(base, field.key);
            const auto contract = rules.catalog.read(base, field.key, type);
            if (contract.evidence == Evidence::incompatible && !rules.catalog.is(type, contract.type)) {
                field.at.fail("incompatible " + base + "." + field.key + " for " + name);
            }
            rules.symbols.expect(base, {name, field.key, field.key, type, field.at, Evidence::pending});
        }
    }
}

} // namespace strix::compiler
