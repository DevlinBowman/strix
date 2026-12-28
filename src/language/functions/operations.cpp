// Widen before arithmetic so overflow, including negation and division at the
// lower limit, produces a source diagnostic instead of an invalid value.
#include "language/functions/operations.hpp"

#include <limits>

namespace strix::expression {

void divisor(std::int64_t value, const Source& at, const std::string& key) {
    if (value != 0) return;

    Diagnostic issue{"DivisionByZero", Phase::runtime, {Layer::world, {}, at}, "division by zero"};
    issue.facts.push_back({key, Number{0}});
    throw Failure(std::move(issue), at.location() + ": division by zero");
}

bool truth(const Scalar& value, const Source& at) {
    const auto* flag = std::get_if<bool>(&value);
    if (!flag) at.fail("expected ^Boolean", "InvalidOperand", Phase::runtime);
    return *flag;
}

static std::int64_t integer(const Scalar& value, const Source& at) {
    const auto* number = std::get_if<Number>(&value);
    if (!number) at.fail("expected ^Integer", "InvalidOperand", Phase::runtime);
    return *number;
}

Number checked(std::int64_t value, const Source& at) {
    if (value < std::numeric_limits<Number>::min() || value > std::numeric_limits<Number>::max()) {
        throw Overflow(at);
    }
    return static_cast<Number>(value);
}

Scalar unary(const std::string& op, const Scalar& value, const Source& at) {
    if (op == "not") return !truth(value, at);
    return checked(-integer(value, at), at);
}

Scalar binary(const std::string& op, const Scalar& left, const Scalar& right, const Source& at) {
    if (op == "==") return left == right;
    if (op == "!=") return !(left == right);
    if (op == "and" || op == "or") return truth(right, at);

    if (op == "+" && std::holds_alternative<std::string>(left)) {
        const auto* text = std::get_if<std::string>(&right);
        if (!text) at.fail("expected ^String after +", "InvalidOperand", Phase::runtime);
        return std::get<std::string>(left) + *text;
    }

    const auto a = integer(left, at);
    const auto b = integer(right, at);
    if (op == "<") return a < b;
    if (op == "<=") return a <= b;
    if (op == ">") return a > b;
    if (op == ">=") return a >= b;
    if (op == "+") return checked(a + b, at);
    if (op == "-") return checked(a - b, at);
    if (op == "*") return checked(a * b, at);

    divisor(b, at);
    if (op == "/") return checked(a / b, at);
    if (op == "%") return checked(a % b, at);
    at.fail("unknown operator " + op, "InvalidOperand", Phase::runtime);
}

} // namespace strix::expression
