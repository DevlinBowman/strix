// A Universe identifies the World vocabulary for automatic collections. The
// runtime still owns live membership and the mechanics of transferring a member.
#pragma once

#include "language/catalog.hpp"

namespace strix::strata {

struct CollectionPolicy {
    static constexpr auto type = "CollectionPolicy";

    std::string base;
    std::string shared;
    std::string owned;
    std::string opening;
    std::string location;

    bool supports(const Catalog& catalog, const std::string& family) const;
    void provideRelationships(Catalog& catalog) const;
};

} // namespace strix::strata
