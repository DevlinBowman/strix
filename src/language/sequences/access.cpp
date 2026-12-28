// Positions in text count Unicode code points. Range selection keeps the source kind,
// even when the result contains a single item or no items.
#include "language/sequences/access.hpp"
#include "language/applications/value.hpp"
#include "language/sequences/combine.hpp"
#include "language/functions/operations.hpp"

#include <algorithm>
#include <iterator>
#include <utf8proc.h>

namespace strix::sequence {

std::int32_t nextPoint(std::string_view& text, const Source& at) {
    utf8proc_int32_t point;
    const auto* bytes = reinterpret_cast<const utf8proc_uint8_t*>(text.data());
    const auto width = utf8proc_iterate(bytes, text.size(), &point);
    if (width < 1) at.fail("expected valid UTF-8 text", "InvalidOperand", Phase::runtime);

    text.remove_prefix(width);
    return point;
}

Number codePoints(std::string_view text, const Source& at) {
    std::int64_t count = 0;
    while (!text.empty()) {
        nextPoint(text, at);
        ++count;
    }
    return expression::checked(count, at);
}

static const std::string& stringValue(const Value& value, const Source& at) {
    const auto* scalar = std::get_if<Scalar>(&value);
    const auto* text = scalar ? std::get_if<std::string>(scalar) : nullptr;
    if (!text) at.fail("expected a string or ordered collection", "InvalidOperand", Phase::runtime);
    return *text;
}

Number length(const Value& value, const Source& at) {
    if (const auto* items = std::get_if<Ordered>(&value)) return expression::checked(items->size(), at);
    if (const auto* numbers = std::get_if<NumberList>(&value)) return expression::checked(numbers->size(), at);
    if (const auto* ids = std::get_if<InstanceList>(&value)) return expression::checked(ids->size(), at);
    if (const auto* facts = std::get_if<Facts>(&value)) return expression::checked(facts->size(), at);
    return codePoints(stringValue(value, at), at);
}

const Scalar& element(const Ordered& items, std::size_t index, const Source& at) {
    if (items.empty()) at.fail("empty collection", "IndexOutOfBounds", Phase::runtime);
    if (index == 0 || index > items.size()) at.fail("collection index out of range", "IndexOutOfBounds", Phase::runtime);
    return items[index - 1];
}

static std::string substring(std::string_view input, Number first, Number last, const Source& at) {
    const auto low = std::min(first, last);
    const auto high = std::max(first, last);
    if (low < 1) at.fail("string index out of range", "IndexOutOfBounds", Phase::runtime);

    std::string result;
    for (std::int64_t i = 1; i <= high; ++i) {
        if (input.empty()) at.fail("string index out of range", "IndexOutOfBounds", Phase::runtime);
        const auto start = input.data();
        nextPoint(input, at);
        if (i < low) continue;

        // For a descending slice, reverse each encoded point and then the whole byte sequence.
        if (first <= last) result.append(start, input.data());
        else result.append(std::make_reverse_iterator(input.data()), std::make_reverse_iterator(start));
    }
    if (first > last) std::reverse(result.begin(), result.end());
    return result;
}

void checkStart(Number first, bool ordered, const Source& at) {
    if (first != 0) return;
    const auto reason = ordered ? "collection index out of range" : "string index out of range";
    at.fail(reason, "IndexOutOfBounds", Phase::runtime);
}

Value select(const Value& value, Number first, std::optional<Number> last, const Source& at) {
    if (const auto* item = std::get_if<Scalar>(&value)) {
        if (const auto* held = std::get_if<Application>(item)) return select(held->data->supplied(at), first, last, at);
    }

    checkStart(first, std::holds_alternative<Ordered>(value), at);
    // Resolve both endpoints before choosing the direction or recognizing the empty prefix.
    if (first < 0 || (last && *last < 0)) {
        const auto size = length(value, at);
        if (first < 0) first = size + first + 1;
        if (last && *last < 0) *last = size + *last + 1;
    }

    const auto* items = std::get_if<Ordered>(&value);
    const bool empty = first == 1 && last == 0;
    if (!items) {
        const auto& text = stringValue(value, at);
        if (empty) return Scalar{std::string{}};
        return Scalar{substring(text, first, last.value_or(first), at)};
    }

    if (empty) return Ordered{};
    if (!last) return unpack(element(*items, first, at));

    element(*items, first, at);
    element(*items, *last, at);
    if (first <= *last) return Ordered(items->begin() + (first - 1), items->begin() + *last);

    const auto begin = std::make_reverse_iterator(items->begin() + first);
    const auto end = std::make_reverse_iterator(items->begin() + (*last - 1));
    return Ordered(begin, end);
}

} // namespace strix::sequence
