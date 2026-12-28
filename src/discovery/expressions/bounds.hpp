// Extract necessary integer bounds from a checked expression without
// evaluating the subject or calling any author functions.
#pragma once

#include "language/catalog.hpp"

#include <limits>

namespace strix::expression {

struct Bounds {
    // The extra width lets strict comparisons at either integer limit
    // describe the empty interval without overflowing.
    std::int64_t lower = std::numeric_limits<Number>::min();
    std::int64_t upper = std::numeric_limits<Number>::max();

    bool empty() const { return lower > upper; }
    bool boundedOnBothSides() const {
        return lower > std::numeric_limits<Number>::min() && upper < std::numeric_limits<Number>::max();
    }
    bool contains(const Bounds& other) const {
        return lower <= other.lower && upper >= other.upper;
    }
};

// Returns true only when the bounds fully express this test. A partial
// bound is necessary for a match but cannot prove that a subject matches.
bool constrain(Bounds& bounds, const Function& body, Slot input, const std::string& field);
std::optional<Bounds> translated(const Bounds& bounds, const Function& body, Slot input,
                                 const std::string& field, std::optional<Slot> result = {});

} // namespace strix::expression
