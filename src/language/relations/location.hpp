// A resolved location preserves the owner and key alongside the optional
// contents. A request can ask about any of them before discarding the path.
#pragma once

#include "language/catalog.hpp"

namespace strix {

struct FieldRead {
    Scalar subject;
    std::string field;
    Scalar value;
    Source at;
};

// A nested query contributes to the calling expression's evidence at
// its authored site. A wider preview may also be collecting the reads.
struct ReadSite {
    const Source* at = nullptr;
    std::vector<FieldRead>* trace = nullptr;
};

struct MissingSubject : Failure {
    explicit MissingSubject(const std::string& detail, const std::string& origin = {})
        : Failure({"Unbound", Phase::runtime, {Layer::world, origin}, detail}) {}
};

struct Location {
    Scalar owner;
    std::string field = {};
    std::optional<Value> value = {};

    Value contents(const std::string& path) const;
};

} // namespace strix
