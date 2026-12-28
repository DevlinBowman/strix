// Convert scalar data explicitly and interpolate it without interpreting the results as Strix code.
#include "standard/operations.hpp"
#include "language/applications/value.hpp"

namespace strix::library::conversion {

static const Scalar& item(const Value& input, const Source& at) {
    const auto* scalar = std::get_if<Scalar>(&input);
    if (!scalar) at.fail("conversion requires a scalar", "InvalidConversion", Phase::runtime);
    return *scalar;
}

static std::string display(const Scalar& value, const Source& at) {
    if (std::holds_alternative<Nested>(value)) at.fail("conversion requires a scalar", "InvalidConversion", Phase::runtime);
    if (const auto* word = std::get_if<std::string>(&value)) return *word;
    if (const auto* number = std::get_if<Number>(&value)) return std::to_string(*number);
    if (const auto* flag = std::get_if<bool>(&value)) return *flag ? "true" : "false";
    if (const auto* atom = std::get_if<Atom>(&value)) return atom->text;
    if (const auto* ref = std::get_if<Reference>(&value)) return ref->name;
    if (const auto* held = std::get_if<Application>(&value)) return spelling(*held);
    if (const auto* event = std::get_if<RecordedAction>(&value)) return spelling(*event);
    return std::get<InstanceId>(value).name;
}

Value string(const Arguments& args, const Source& at) {
    return Scalar{display(item(args[0], at), at)};
}

Value integer(const Arguments& args, const Source& at) {
    const auto& value = item(args[0], at);
    if (const auto* flag = std::get_if<bool>(&value)) return Scalar{Number{*flag}};
    if (std::holds_alternative<Number>(value)) return value;
    if (const auto* word = std::get_if<std::string>(&value)) return Scalar{number(*word, at)};
    at.fail("expected an integer, Boolean or decimal string", "InvalidConversion", Phase::runtime);
}

Value boolean(const Arguments& args, const Source& at) {
    const auto& value = item(args[0], at);
    if (std::holds_alternative<bool>(value)) return value;
    if (const auto* number = std::get_if<Number>(&value)) {
        if (*number == 0 || *number == 1) return Scalar{*number == 1};
    }
    if (const auto* word = std::get_if<std::string>(&value)) {
        if (*word == "true" || *word == "1") return Scalar{true};
        if (*word == "false" || *word == "0") return Scalar{false};
    }
    at.fail("expected true, false, 1 or 0", "InvalidConversion", Phase::runtime);
}

Value format(const Arguments& args, const Source& at) {
    const auto& pattern = text(args[0]);
    const auto* items = std::get_if<Ordered>(&args[1]);
    const auto count = items ? items->size() : 1;
    std::size_t index = 0;
    std::string result;
    for (std::size_t i = 0; i < pattern.size(); ++i) {
        const auto ch = pattern[i];
        if (ch != '{' && ch != '}') {
            result += ch;
            continue;
        }

        if (++i == pattern.size()) at.fail("unmatched brace in S.format", "InvalidConversion", Phase::runtime);
        if (pattern[i] == ch) {
            result += ch;
            continue;
        }
        if (ch != '{' || pattern[i] != '}') at.fail("expected {}, {{ or }} in S.format", "InvalidConversion", Phase::runtime);
        if (index == count) at.fail("too few values for S.format", "InvalidConversion", Phase::runtime);

        result += display(items ? items->at(index) : item(args[1], at), at);
        ++index;
    }

    if (index != count) at.fail("too many values for S.format", "InvalidConversion", Phase::runtime);
    return Scalar{std::move(result)};
}

} // namespace strix::library::conversion
