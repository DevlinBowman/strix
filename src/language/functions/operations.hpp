// All expression operations share one checked integer range and strict Boolean
// semantics. The caller decides which operands need evaluating.
#pragma once

#include "language/catalog.hpp"

namespace strix::expression {

void divisor(std::int64_t value, const Source& at, const std::string& key = "divisor");

struct Overflow : Failure {
    explicit Overflow(const Source& at)
        : Failure({"IntegerOverflow", Phase::runtime, {Layer::world, {}, at}, "integer overflow"},
                  at.location() + ": integer overflow") {}
};

Number checked(std::int64_t value, const Source& at);
bool truth(const Scalar& value, const Source& at);
Scalar unary(const std::string& op, const Scalar& value, const Source& at);
Scalar binary(const std::string& op, const Scalar& left, const Scalar& right, const Source& at);

} // namespace strix::expression
