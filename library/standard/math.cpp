// Reuse Strix integer checks and widen intermediate totals before rounding or narrowing.
#include "standard/operations.hpp"
#include "language/functions/operations.hpp"

#include <algorithm>
#include <cstdlib>

namespace strix::library::math {

Value absolute(const Arguments& args, const Source& at) {
    const auto value = static_cast<std::int64_t>(integerValue(args[0]));
    return Scalar{expression::checked(std::abs(value), at)};
}

Value minimum(const Arguments& args, const Source&) {
    return Scalar{std::min(integerValue(args[0]), integerValue(args[1]))};
}

Value maximum(const Arguments& args, const Source&) {
    return Scalar{std::max(integerValue(args[0]), integerValue(args[1]))};
}

Value clamp(const Arguments& args, const Source& at) {
    const auto low = integerValue(args[1]);
    const auto high = integerValue(args[2]);
    if (low > high) at.fail("S.math.clamp requires low <= high", "InvalidOperand", Phase::runtime);

    return Scalar{std::clamp(integerValue(args[0]), low, high)};
}

static Number rounded(std::int64_t numerator, std::int64_t denominator, const Source& at) {
    expression::divisor(denominator, at, "denominator");

    auto result = numerator / denominator;
    const auto remainder = numerator % denominator;
    if (2 * std::abs(remainder) >= std::abs(denominator)) {
        result += (numerator < 0) == (denominator < 0) ? 1 : -1;
    }
    return expression::checked(result, at);
}

Value round(const Arguments& args, const Source& at) {
    return Scalar{rounded(integerValue(args[0]), integerValue(args[1]), at)};
}

static std::int64_t total(const Ordered& items) {
    std::int64_t result = 0;
    for (const auto& item : items) result += std::get<Number>(item);
    return result;
}

Value sum(const Arguments& args, const Source& at) {
    return Scalar{expression::checked(total(std::get<Ordered>(args[0])), at)};
}

Value average(const Arguments& args, const Source& at) {
    const auto& items = std::get<Ordered>(args[0]);
    if (items.empty()) at.fail("cannot average an empty collection", "InvalidOperand", Phase::runtime);

    return Scalar{rounded(total(items), items.size(), at)};
}

} // namespace strix::library::math
