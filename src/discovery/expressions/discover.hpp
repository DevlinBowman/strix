// Check inferred requirements and closed operands on the linked expression graph.
#pragma once

#include "language/catalog.hpp"

namespace strix::expression {

void checkConstants(const Function& body, const Catalog& catalog, Symbols& symbols);
void discover(Functions& bodies, const Functions& functions, const Catalog& catalog, Symbols& symbols);

} // namespace strix::expression
