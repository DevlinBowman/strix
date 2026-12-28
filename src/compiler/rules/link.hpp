// Build selectors and typed clauses before sharing the completed rulebook with readers.
#pragma once

#include "language/rules/rules.hpp"

namespace strix::compiler {

void indexBranches(Rulebook& rules, Module& module);
void linkSelectors(Rulebook& rules);
void bindMutations(Rulebook& rules, expression::Function& body);
void linkRelationshipRequirements(Rulebook& rules);
void linkLiveParameters(Rulebook& rules);

} // namespace strix::compiler
