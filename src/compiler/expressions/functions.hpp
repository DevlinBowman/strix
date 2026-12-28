// Bind authored functions and inline expressions against the same symbol table and catalog.
#pragma once

#include "language/catalog.hpp"

namespace strix {

namespace expression {
void orderedChange(Function& function, const Scope& scope, const Symbols& symbols, const Binding& clause);
}

Functions readFunctions(const Declarations& definitions, Symbols& symbols);
void linkFunctions(Functions& functions, const Catalog& catalog, Symbols& symbols);
void linkExpressions(Functions& bodies, const Functions& functions, const Catalog& catalog, Symbols& symbols);
expression::Function bindExpression(const Symbols& symbols,
                                    const std::string& owner, const Binding& context,
                                    const std::string& type, const Binding& body, const std::string& result,
                                    const std::vector<Binding>& inputs,
                                    bool writes = false);

} // namespace strix
