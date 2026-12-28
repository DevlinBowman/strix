// Widen before counting or stepping so closed ranges can include either
// extreme of a Strix integer. Reject oversized sequences before allocation.
#include "language/ranges/range.hpp"

namespace strix {

static std::string trim(const std::string& text) {
    const auto start = text.find_first_not_of(" \t");
    if (start == std::string::npos) return {};
    return text.substr(start, text.find_last_not_of(" \t") - start + 1);
}

std::optional<Range> readRange(const std::string& text, const Source& at) {
    const auto dots = text.find("..");
    if (dots == std::string::npos || text.find('"') != std::string::npos) return {};

    const auto first = trim(text.substr(0, dots));
    const auto tail = trim(text.substr(dots + 2));
    const auto split = tail.find_first_of(" \t");
    const auto last = tail.substr(0, split);
    if (first.empty() || last.empty()) at.fail("expected two range endpoints", "InvalidRange", Phase::runtime);

    std::string step;
    if (split != std::string::npos) {
        const auto extra = trim(tail.substr(split));
        if (extra.substr(0, extra.find_first_of(" \t")) != "step") at.fail("expected step after range", "InvalidRange", Phase::runtime);
        step = trim(extra.substr(4));
        if (step.empty()) at.fail("expected an integer after step", "InvalidRange", Phase::runtime);
    }
    return Range{first, last, step, at};
}

NumberList enumerate(const Range& range, const Endpoint& lookup) {
    const auto endpoint = [&](const std::string& token) -> std::int64_t {
        if (token.front() != '@') return number(token, range.at);
        if (!addressPath(token.substr(1))) range.at.fail("invalid range endpoint " + token, "InvalidRange", Phase::runtime);
        return lookup(token.substr(1), range.at);
    };

    const auto first = endpoint(range.first);
    const auto last = endpoint(range.last);
    const auto step = range.step.empty() ? (last < first ? -1 : 1) : endpoint(range.step);
    if (!step) range.at.fail("range step cannot be zero", "InvalidRange", Phase::runtime);
    if ((last > first && step < 0) || (last < first && step > 0)) {
        range.at.fail("range step points away from the endpoint", "InvalidRange", Phase::runtime);
    }

    const auto count = (last - first) / step + 1;
    if (count > static_cast<std::int64_t>(rangeLimit)) range.at.fail("range exceeds 100000 values", "InvalidRange", Phase::runtime);

    NumberList values;
    values.reserve(count);
    for (std::int64_t i = 0; i < count; ++i) values.push_back(static_cast<Number>(first + i * step));
    return values;
}

} // namespace strix
