// Each universe links its own declarations once. Worlds can share the linked
// functions while retaining independent symbols, instances and evaluation state.
#pragma once

#include "language/functions/world_view.hpp"
#include "language/values.hpp"
#include "language/universe/collections.hpp"
#include "language/universe/roles.hpp"

namespace strix::strata {

const std::map<std::string, NativeType>& clauseTypes();

class Universe {
public:
    // Every world starts with the native contracts. A universe can supply
    // its own policy for either role or introduce additional roles.
    explicit Universe(Document source = {});

    const Module& module() const { return code; }
    const Definition& role(const std::string& name) const { return catalog.definition(name); }
    const Roles& roles() const { return linked; }
    const CollectionPolicy* collectionPolicy() const { return collections ? &*collections : nullptr; }
    Evaluation evaluation() const;

    const expression::Function& policy(const std::string& role, const std::string& key) const;
    Scalar invoke(const std::string& role, const std::string& key,
                  const std::vector<Scalar>& values, const std::vector<Deferred>& deferred = {}) const;

private:
    void linkCollections(const Declaration& contract);

    std::optional<CollectionPolicy> collections;
    Module code;
    Catalog catalog;
    Roles linked;
};

} // namespace strix::strata
