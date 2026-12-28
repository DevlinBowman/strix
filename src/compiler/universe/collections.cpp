// Link at most one complete collection vocabulary per Universe. Families are
// resolved against each World later, so a Universe can serve unrelated Worlds.
#include "language/universe/universe.hpp"

namespace strix::strata {

void Universe::linkCollections(const Declaration& contract) {
    const auto& source = code.definitions.at(contract.name);
    if (!catalog.instantiable(contract.name)) source.at.fail("expected a definition for " + contract.name);

    // A Universe can restate the contract. Use the native declaration to
    // check its shape even when no World has requested membership yet.
    const auto& schema = catalog.definition(contract.name).schema;
    for (const auto& required : contract.bindings) {
        const auto found = schema.find(required.key);
        if (found == schema.end()) source.at.fail("missing " + required.key + " on " + contract.name);

        const auto& field = found->second;
        const bool scalar = !field.live && !field.many && !field.ordered && field.keyType.empty();
        if (!scalar || "^" + field.type != required.value) {
            field.at.fail("expected " + required.value + " for " + contract.name + "." + required.key);
        }
    }

    for (const auto& [name, shape] : catalog.definitions()) {
        if (name == CollectionPolicy::type || !catalog.is(name, CollectionPolicy::type)) continue;
        if (collections) shape.at.fail("expected one collection policy per Universe");

        const auto value = [&](const std::string& field) {
            if (!shape.find(field)) shape.at.fail("missing " + field + " on " + name);
            return get<Atom>(shape.values, field).text;
        };

        CollectionPolicy policy{
            value("base"), value("shared"), value("owned"),
            value("opening"), value("location")
        };
        if (policy.base == policy.shared || policy.base == policy.owned || policy.shared == policy.owned) {
            shape.at.fail("expected distinct base, shared and owned collection types");
        }

        collections = std::move(policy);
    }
}

} // namespace strix::strata
