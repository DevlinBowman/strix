// Combining sequences copies their outer entries. Only a constructor wraps a sequence as one entry.
#include "language/sequences/combine.hpp"
#include "language/functions/operations.hpp"
#include "language/ranges/range.hpp"

#include <algorithm>

namespace strix::sequence {

void Extent::include(const Scalar& item, const Source& at) {
    ++size;
    if (const auto* nested = std::get_if<Nested>(&item)) {
        size += nested->data->size;
        depth = std::max(depth, nested->data->depth + 1);
    }

    if (size > rangeLimit) at.fail("collection exceeds 100000 values", "EvaluationLimit", Phase::runtime);
    if (depth > 64) at.fail("collection nesting exceeds 64 levels", "EvaluationLimit", Phase::runtime);
}

static Extent extent(const Ordered& items, const Source& at) {
    Extent result;
    for (const auto& item : items) result.include(item, at);
    return result;
}

void validate(const Ordered& items, const Source& at) {
    extent(items, at);
}

Scalar pack(const Value& value, const Source& at) {
    if (const auto* scalar = std::get_if<Scalar>(&value)) return *scalar;

    const auto* items = std::get_if<Ordered>(&value);
    if (!items) at.fail("expected a scalar or ordered value", "InvalidOperand", Phase::runtime);

    const auto shape = extent(*items, at);
    return Nested{std::make_shared<const Nested::Contents>(Nested::Contents{*items, shape.size, shape.depth})};
}

Value unpack(const Scalar& item) {
    if (const auto* nested = std::get_if<Nested>(&item)) return nested->data->items;
    return item;
}

Value combine(const Value& left, const Value& right, const Source& at) {
    if (const auto* items = std::get_if<Ordered>(&left)) {
        auto result = *items;
        if (const auto* tail = std::get_if<Ordered>(&right)) {
            result.insert(result.end(), tail->begin(), tail->end());
        } else {
            result.push_back(pack(right, at));
        }

        validate(result, at);
        return result;
    }

    const auto* first = std::get_if<Scalar>(&left);
    const auto* second = std::get_if<Scalar>(&right);
    if (!first || !second) at.fail("expected an ordered left operand for +", "InvalidOperand", Phase::runtime);
    return expression::binary("+", *first, *second, at);
}

} // namespace strix::sequence
