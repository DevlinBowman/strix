// Supply live relationship types only for collection families declared by the
// selected Universe and present in this World's catalog.
#include "language/universe/collections.hpp"

namespace strix::strata {

bool CollectionPolicy::supports(const Catalog& catalog, const std::string& family) const {
    return catalog.is(family, base);
}

void CollectionPolicy::provideRelationships(Catalog& catalog) const {
    const bool hasOwned = supports(catalog, owned);
    if (!hasOwned && !supports(catalog, shared)) return;

    catalog.provideRelationship(location, base);
    if (!hasOwned) return;

    for (const auto& [name, model] : catalog.definitions()) {
        if (catalog.is(name, owned)) catalog.provideRelationship(name, name);
    }
}

} // namespace strix::strata
