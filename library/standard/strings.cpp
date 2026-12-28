// Partition and transform text literally, preserving whitespace, duplicates and empty pieces.
// Count Unicode scalar values only after validating the UTF-8 sequence.
#include "standard/operations.hpp"
#include "language/sequences/access.hpp"
#include "language/functions/operations.hpp"
#include "language/ranges/range.hpp"

#include <utf8proc.h>
#include <string_view>

namespace strix::library::strings {

Value split(const Arguments& args, const Source& at) {
    const auto& source = text(args[0]);
    const auto& delimiter = text(args[1]);
    if (delimiter.empty()) at.fail("S.string.split requires a nonempty delimiter", "InvalidOperand", Phase::runtime);

    Ordered pieces;
    std::size_t start = 0;
    while (true) {
        if (pieces.size() == rangeLimit) at.fail("split exceeds 100000 values", "InvalidOperand", Phase::runtime);

        const auto next = source.find(delimiter, start);
        pieces.emplace_back(source.substr(start, next - start));
        if (next == std::string::npos) return pieces;

        start = next + delimiter.size();
    }
}

Value join(const Arguments& args, const Source&) {
    const auto& items = std::get<Ordered>(args[0]);
    const auto& delimiter = text(args[1]);
    std::string result;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i) result += delimiter;
        result += std::get<std::string>(items[i]);
    }
    return Scalar{std::move(result)};
}

Value replace(const Arguments& args, const Source& at) {
    const auto& source = text(args[0]);
    const auto& search = text(args[1]);
    const auto& replacement = text(args[2]);
    if (search.empty()) at.fail("S.string.replace requires nonempty search text", "InvalidOperand", Phase::runtime);

    std::string result;
    std::size_t start = 0;
    while (true) {
        const auto next = source.find(search, start);
        result.append(source, start, next - start);
        if (next == std::string::npos) return Scalar{std::move(result)};

        result += replacement;
        start = next + search.size();
    }
}

Value contains(const Arguments& args, const Source&) {
    return Scalar{text(args[0]).find(text(args[1])) != std::string::npos};
}

Value trim(const Arguments& args, const Source&) {
    const auto& source = text(args[0]);
    const auto space = " \t\r\n\v\f";
    const auto start = source.find_first_not_of(space);
    if (start == std::string::npos) return Scalar{std::string{}};

    return Scalar{source.substr(start, source.find_last_not_of(space) - start + 1)};
}

Value length(const Arguments& args, const Source& at) {
    return Scalar{sequence::length(args[0], at)};
}

Value find(const Arguments& args, const Source& at) {
    const std::string_view source = text(args[0]);
    const auto index = source.find(text(args[1]));
    if (index == std::string_view::npos) return Scalar{Number{0}};

    const std::int64_t before = sequence::codePoints(source.substr(0, index), at);
    return Scalar{expression::checked(before + 1, at)};
}

static Value changeCase(std::string_view input, const Source& at, utf8proc_int32_t (*map)(utf8proc_int32_t)) {
    std::string result;
    while (!input.empty()) {
        const auto point = map(sequence::nextPoint(input, at));
        utf8proc_uint8_t bytes[4];
        const auto length = utf8proc_encode_char(point, bytes);
        result.append(reinterpret_cast<const char*>(bytes), length);
    }
    return Scalar{std::move(result)};
}

Value upper(const Arguments& args, const Source& at) {
    return changeCase(text(args[0]), at, utf8proc_toupper);
}

Value lower(const Arguments& args, const Source& at) {
    return changeCase(text(args[0]), at, utf8proc_tolower);
}

} // namespace strix::library::strings
