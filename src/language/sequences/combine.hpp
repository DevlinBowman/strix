// Share the boundary between an item and its contents across constructors, access and addition.
#pragma once

#include "language/catalog.hpp"

namespace strix::sequence {

// Enforce the same size and nesting limits while a result is still being built.
struct Extent {
    std::size_t size = 0;
    std::size_t depth = 1;

    void include(const Scalar& item, const Source& at);
};

Scalar pack(const Value& value, const Source& at);
Value unpack(const Scalar& item);
void validate(const Ordered& items, const Source& at);
Value combine(const Value& left, const Value& right, const Source& at);

} // namespace strix::sequence
