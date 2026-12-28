// Read declared bindings without constructing a World. Runtime traversal
// supplies the additional fields and participants that depend on a run.
#pragma once

#include "interpreter/evaluation.hpp"

namespace strix::relations {

using Points = std::vector<Scalar>;
using Keys = std::vector<std::string>;

struct Reader {
    const Evaluation& view;
    ReadSite site;

    Reader(const Evaluation& view, ReadSite site) : view(view), site(site) {}
    virtual ~Reader() = default;

    virtual Facts contracts(const Reference& source) const;
    virtual Keys keys(const Scalar& source) const;
    Points follow(const Scalar& source, const Keys& path, const InstanceId* endpoint = nullptr) const;

protected:
    static void stored(Keys& keys, const Fields& fields);
    virtual void step(Points& next, const Scalar& source, const std::string& key,
                      const InstanceId* endpoint) const;
};

} // namespace strix::relations
