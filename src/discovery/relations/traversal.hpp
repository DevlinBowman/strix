// Extend declaration traversal with live individuals, zones, membership
// and the participant contracts contributed by a World's rules.
#pragma once

#include "interpreter/relations/reader.hpp"
#include "runtime/world.hpp"

namespace strix::relations {

struct Traversal final : Reader {
    const World& world;

    Traversal(const World& world, const Evaluation& view, ReadSite site)
        : Reader(view, site), world(world) {}

    bool offers(const std::string& name, const std::string& key) const;
    Facts contracts(const Reference& source) const override;
    Keys keys(const Scalar& source) const override;

private:
    void step(Points& next, const Scalar& source, const std::string& key,
              const InstanceId* endpoint) const override;
};

} // namespace strix::relations
