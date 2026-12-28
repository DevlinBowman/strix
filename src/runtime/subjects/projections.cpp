// Resolve the session path before projecting a value, preserving a missing
// subject as a negative answer only for an existence check.
#include "runtime/world.hpp"

namespace strix {

Value World::projectSubject(const Request& input) const {
    const auto& result = input.projection;

    const auto path = address(input.path);
    if (path.kind == Address::Kind::unresolved) {
        if (result == "exists") return Scalar{false};
        throw runtimeFailure("Undefined", "unknown subject " + input.path, input.path);
    }

    if (result == "exists") {
        try {
            const auto target = locate(identify(path), input.path);
            return Scalar{target.field.empty() || target.value.has_value()};
        } catch (const MissingSubject&) {
            return Scalar{false};
        }
    }

    return evaluation().projectValue(input, locate(identify(path), input.path));
}

} // namespace strix
