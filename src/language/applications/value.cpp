// Compare held requests by their actual participants. Display their original
// positions even when some are still open or the assignment later changes.
#include "language/applications/value.hpp"
#include "frontend/source/strings.hpp"

#include <algorithm>

namespace strix {

bool Application::Data::open() const {
    return std::any_of(inputs.begin(), inputs.end(), [](const auto& item) { return !item; });
}

Ordered Application::Data::supplied(const Source& at) const {
    Ordered result;
    for (const auto& item : inputs) {
        if (!item) at.fail("supply every input or ask about " + operation.address(), "Indeterminate", Phase::runtime);

        result.push_back(*item);
    }
    return result;
}

bool Application::operator==(const Application& other) const {
    if (data == other.data) return true;
    return data && other.data && data->operation == other.data->operation && data->inputs == other.data->inputs;
}

Value RecordedAction::Data::answer(const std::string& query, const Source& at) const {
    if (query == "?inputs") return inputs;
    if (query == "?changes") return changes;
    if (query == "?reason") return reason;
    if (query == "?reads") at.fail("field reads were not retained for this occurrence", "Indeterminate", Phase::runtime);
    at.fail("expected a specified action", "InvalidOperand", Phase::runtime);
}

Application application(Operation head, Positions inputs) {
    Application::Data data{std::move(head), std::move(inputs)};
    return {std::make_shared<const Application::Data>(std::move(data))};
}

const Application& specified(const Value& value, const Source& at) {
    const auto* scalar = std::get_if<Scalar>(&value);
    const auto* result = scalar ? std::get_if<Application>(scalar) : nullptr;
    if (!result || !result->data) at.fail("expected a specified action", "InvalidOperand", Phase::runtime);

    return *result;
}

static std::string operand(const Scalar& value) {
    if (const auto* id = std::get_if<InstanceId>(&value)) return "@" + id->name;
    if (const auto* ref = std::get_if<Reference>(&value)) return "@" + ref->name;
    if (const auto* flag = std::get_if<bool>(&value)) return *flag ? "true" : "false";
    if (const auto* number = std::get_if<Number>(&value)) return std::to_string(*number);
    if (const auto* text = std::get_if<std::string>(&value)) return quoteText(*text);
    if (const auto* atom = std::get_if<Atom>(&value)) return atom->text;
    if (const auto* held = std::get_if<Application>(&value)) return spelling(*held);
    if (const auto* event = std::get_if<RecordedAction>(&value)) return spelling(*event);

    throw runtimeFailure("InvalidOperand", "expected a scalar action argument");
}

std::string spelling(const Application& request) {
    const auto& [head, inputs] = *request.data;
    std::string result = head.slot.empty() ? "[" : "[@";
    result += head.address();
    for (const auto& item : inputs) result += item ? " " + operand(*item) : " _";
    return result + "]";
}

std::string spelling(const RecordedAction& occurrence) {
    return "executed " + spelling(occurrence.data->request);
}

} // namespace strix
