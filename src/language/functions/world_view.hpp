// Bind an expression to a read-only World. Questions, counts and action
// previews share a view, with no authority to publish changes.
#pragma once

#include "language/applications/value.hpp"
#include "language/relations/location.hpp"

#include <functional>

namespace strix {

struct Evaluation;
using Deferred = std::function<Location(const Evaluation&)>;

struct WorldView {
    using Read = std::function<Value(const Evaluation&)>;

    virtual void check(const Application& request, const Source& at) const = 0;
    virtual Value inquire(const Application& request, const std::string& query, const Source& at) const = 0;
    virtual Value after(const Application& request, const Source& at, const Read& read) const = 0;
    virtual Value related(const std::optional<Scalar>& source, const std::string& path,
                          const std::optional<Scalar>& target, ReadSite site) const = 0;
    virtual Number count(const Value& value, const Source& at) const = 0;

protected:
    ~WorldView() = default;
};

} // namespace strix
