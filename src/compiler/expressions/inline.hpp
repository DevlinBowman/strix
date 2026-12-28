// Link an inline value or predicate using the capture types supplied by the caller.
#pragma once

#include "language/rules/rules.hpp"

namespace strix {

expression::Function compileValue(const Rulebook& rules, const Binding& entry,
                                  const std::vector<Binding>& fields);
expression::Function compilePredicate(const Rulebook& rules, Symbols& symbols, const std::string& selector,
                                      const std::string& model, const Binding& filter,
                                      const std::vector<Binding>& inputs);

} // namespace strix
