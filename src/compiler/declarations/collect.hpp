// Collect source into modules and expand contributions before resolving their types.
#pragma once

#include "language/catalog.hpp"

namespace strix {

Module collect(Document source, const NativeNames& native = {}, ExternalBindings bindings = ExternalBindings::data,
               Layer layer = Layer::world);
void mergeRelationships(Document& source);
void expandOpenings(Module& module);

} // namespace strix
