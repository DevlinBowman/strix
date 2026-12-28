// A conjunction requires both operands. Unrecognized expressions contribute
// no evidence, so an unrelated field, branch or call cannot tighten a bound.
#include "discovery/expressions/bounds.hpp"
#include "language/functions/operations.hpp"

#include <algorithm>

namespace strix::expression {

static bool reads(const Node& node, Slot input, const std::string& field) {
    return node.kind == Kind::field && node.inputs.front() == input && node.text == field;
}

static bool integer(const Node& node) {
    return node.kind == Kind::literal && node.type == "Integer";
}

static bool intersect(Bounds& bounds, const Function& body, const Node& node,
                      Slot input, const std::string& field) {
    if (node.kind != Kind::binary) return false;

    const auto& left = body.nodes[node.inputs[0]];
    const auto& right = body.nodes[node.inputs[1]];
    const auto& op = node.text;
    if (op == "and") {
        const bool first = intersect(bounds, body, left, input, field);
        const bool second = intersect(bounds, body, right, input, field);
        return first && second;
    }

    const bool reversed = reads(right, input, field);
    const auto& literal = reversed ? left : right;
    if (!integer(literal) || (!reversed && !reads(left, input, field))) return false;

    const std::int64_t value = number(literal.text, literal.at);
    if (op == "==") {
        bounds.lower = std::max(bounds.lower, value);
        bounds.upper = std::min(bounds.upper, value);
    } else if (op == (reversed ? "<=" : ">=")) {
        bounds.lower = std::max(bounds.lower, value);
    } else if (op == (reversed ? ">=" : "<=")) {
        bounds.upper = std::min(bounds.upper, value);
    } else if (op == (reversed ? "<" : ">")) {
        bounds.lower = std::max(bounds.lower, value + 1);
    } else if (op == (reversed ? ">" : "<")) {
        bounds.upper = std::min(bounds.upper, value - 1);
    } else {
        return false;
    }
    return true;
}

bool constrain(Bounds& bounds, const Function& body, Slot input, const std::string& field) {
    return intersect(bounds, body, body.nodes[body.result], input, field);
}

std::optional<Bounds> translated(const Bounds& bounds, const Function& body, Slot input,
                                 const std::string& field, std::optional<Slot> result) {
    if (bounds.empty()) return {};
    const auto& root = body.nodes[result.value_or(body.result)];
    if (integer(root)) {
        const auto value = number(root.text, root.at);
        return Bounds{value, value};
    }

    if (root.kind != Kind::binary || (root.text != "+" && root.text != "-")) return {};
    if (!reads(body.nodes[root.inputs[0]], input, field)) return {};

    const auto& amount = body.nodes[root.inputs[1]];
    if (!integer(amount)) return {};

    // Both operations are increasing with a fixed right operand. Use the
    // evaluator's checked arithmetic and omit a claim if either endpoint fails.
    const auto value = number(amount.text, amount.at);
    const auto apply = [&](Number n) {
        return std::get<Number>(binary(root.text, n, value, root.at));
    };

    try {
        return Bounds{apply(static_cast<Number>(bounds.lower)), apply(static_cast<Number>(bounds.upper))};
    } catch (const Overflow&) {
        return {};
    }
}

} // namespace strix::expression
