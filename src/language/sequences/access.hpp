// Share one-based access and length between expressions, requests and library functions.
#pragma once

#include "language/catalog.hpp"

#include <optional>
#include <string_view>

namespace strix::sequence {

void checkStart(Number first, bool ordered, const Source& at);
Number length(const Value& value, const Source& at);
Number codePoints(std::string_view text, const Source& at);
std::int32_t nextPoint(std::string_view& text, const Source& at);
const Scalar& element(const Ordered& items, std::size_t index, const Source& at);
Value select(const Value& value, Number first, std::optional<Number> last, const Source& at);

} // namespace strix::sequence
