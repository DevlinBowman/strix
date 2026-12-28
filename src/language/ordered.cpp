// Decode ordered entries through the same scalar and reference checks as ordinary fields.
#include "language/values.hpp"
#include "language/sequences/combine.hpp"

namespace strix {

bool sequenceValue(const Value& value) {
    return std::holds_alternative<Ordered>(value) || std::holds_alternative<NumberList>(value) ||
           std::holds_alternative<InstanceList>(value) || std::holds_alternative<Facts>(value);
}

// A question keeps its native answer for inspection. Ordered consumers see
// one item per fact, retaining both endpoints and the same Atom as ?key.
void normalizeSequence(Value& value, const Source& at) {
    if (const auto* item = std::get_if<Scalar>(&value)) {
        if (std::holds_alternative<Nested>(*item)) value = sequence::unpack(*item);
    } else if (const auto* numbers = std::get_if<NumberList>(&value)) {
        value = Ordered(numbers->begin(), numbers->end());
    } else if (const auto* ids = std::get_if<InstanceList>(&value)) {
        value = Ordered(ids->begin(), ids->end());
    } else if (const auto* facts = std::get_if<Facts>(&value)) {
        Ordered rows;
        rows.reserve(facts->size());
        for (const auto& fact : *facts) {
            const Ordered row{fact.source, Atom{fact.path}, fact.target};
            rows.push_back(sequence::pack(row, at));
        }
        value = std::move(rows);
    }
}

Scalar orderedItem(const Catalog& catalog, const Binding& entry, const std::string& type,
                   const Catalog::LiveType& lookup) {
    if (entry.ordered) {
        if (!type.empty()) entry.at.fail("expected ^" + type + ", got an ordered value");
        return sequence::pack(orderedValues(catalog, entry, {}, lookup), entry.at);
    }

    const auto& text = entry.value;
    if (text.find('@') != 0) {
        const auto expected = type.empty() ? literalType(text) : type;
        if (expected.empty()) entry.at.fail("expected a scalar ordered item");
        return scalar(catalog, expected, text, entry.at);
    }

    const auto name = text.substr(1);
    if (!symbol(name)) entry.at.fail("invalid ordered reference " + text);
    if (catalog.knows(name)) return scalar(catalog, type.empty() ? name : type, text, entry.at);

    const auto model = lookup ? lookup(name) : std::string{};
    if (model.empty()) entry.at.fail("unknown ordered reference " + text);
    if (!type.empty() && !catalog.is(model, type)) {
        entry.at.fail(text + " does not satisfy ^" + type);
    }
    return InstanceId{name};
}

Ordered orderedValues(const Catalog& catalog, const Binding& binding, const std::string& type,
                      const Catalog::LiveType& lookup) {
    if (!binding.value.empty()) binding.at.fail("expected ordered values for " + binding.key);

    Ordered result;
    for (const auto& entry : binding.entries) {
        result.push_back(orderedItem(catalog, entry, type, lookup));
    }
    sequence::validate(result, binding.at);
    return result;
}

} // namespace strix
