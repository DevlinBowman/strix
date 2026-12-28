// Apply RE2 patterns to UTF-8 text. Return matches as ordinary ordered strings for iteration.
#include "standard/operations.hpp"
#include "language/ranges/range.hpp"

#include <re2/re2.h>
#include <re2/stringpiece.h>

namespace strix::library::patterns {

struct Pattern {
    const std::string& source;
    RE2 regex;

    Pattern(const Arguments& args, const Source& at)
        : source(text(args[0])), regex(text(args[1]), RE2::Quiet) {
        if (!regex.ok()) at.fail("invalid pattern: " + regex.error(), "InvalidOperand", Phase::runtime);
    }
};

Value match(const Arguments& args, const Source& at) {
    const Pattern pattern(args, at);
    return Scalar{RE2::PartialMatch(pattern.source, pattern.regex)};
}

Value capture(const Arguments& args, const Source& at) {
    const Pattern pattern(args, at);
    const auto count = pattern.regex.NumberOfCapturingGroups();
    if (count > static_cast<int>(rangeLimit)) at.fail("too many capture groups", "InvalidOperand", Phase::runtime);

    std::vector<re2::StringPiece> groups(count + 1);
    if (!pattern.regex.Match(pattern.source, 0, pattern.source.size(), RE2::UNANCHORED,
                             groups.data(), count + 1)) return Ordered{};

    Ordered result;
    for (int i = count ? 1 : 0; i <= count; ++i) {
        const auto& group = groups[i];
        result.emplace_back(group.empty() ? std::string{} : std::string(group.data(), group.size()));
    }
    return result;
}

Value matches(const Arguments& args, const Source& at) {
    const Pattern pattern(args, at);
    const auto& source = pattern.source;
    std::size_t start = 0;
    Ordered result;
    re2::StringPiece found;
    while (pattern.regex.Match(source, start, source.size(), RE2::UNANCHORED, &found, 1)) {
        if (result.size() == rangeLimit) at.fail("pattern exceeds 100000 matches", "InvalidOperand", Phase::runtime);

        result.emplace_back(found.empty() ? std::string{} : std::string(found.data(), found.size()));
        if (source.empty()) break;

        start = found.data() - source.data() + found.size();
        if (!found.empty()) continue;
        if (start == source.size()) break;

        // A zero-width match consumes no bytes. Resume at the next code point.
        ++start;
        while (start < source.size() && (source[start] & 0xc0) == 0x80) ++start;
    }
    return result;
}

Value substitute(const Arguments& args, const Source& at) {
    const Pattern pattern(args, at);
    const auto& replacement = text(args[2]);
    std::string reason;
    if (!pattern.regex.CheckRewriteString(replacement, &reason)) at.fail("invalid replacement: " + reason, "InvalidOperand", Phase::runtime);

    auto result = pattern.source;
    RE2::GlobalReplace(&result, pattern.regex, replacement);
    return Scalar{std::move(result)};
}

} // namespace strix::library::patterns
