// Invoke linked Universe policies in their own evaluation context.
#include "interpreter/evaluation.hpp"
#include "language/universe/universe.hpp"

namespace strix::strata {

Evaluation Universe::evaluation() const {
    return {code.functions, catalog, code.symbols};
}

Scalar Universe::invoke(const std::string& name, const std::string& key, const std::vector<Scalar>& values,
                        const std::vector<Deferred>& deferred) const {
    return evaluation().evaluate(policy(name, key), values, nullptr, deferred);
}

} // namespace strix::strata
