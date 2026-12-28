// One inclusive integer sequence supplies both subject queries and opening
// fields. The caller resolves endpoint paths in the appropriate scope.
#pragma once

#include "language/catalog.hpp"

namespace strix {

struct Range {
    std::string first;
    std::string last;
    std::string step;
    Source at;
};

using Endpoint = std::function<Number(const std::string&, const Source&)>;
constexpr std::size_t rangeLimit = 100000;

std::optional<Range> readRange(const std::string& text, const Source& at);
NumberList enumerate(const Range& range, const Endpoint& lookup);

} // namespace strix
