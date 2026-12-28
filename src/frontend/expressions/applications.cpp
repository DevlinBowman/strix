// Read an operation and its operands with the ordinary expression parser.
// Only a whole input written as _ leaves a position open for matching.
#include "frontend/expressions/parser.hpp"

namespace strix::expression {

bool applicationQuery(const std::string& token) {
    return token == "?inputs" || token == "?changes" || token == "?reason" || token == "?reads";
}

// The command owns only a leading ! and an optional final result name.
// Arrows within an operand or a quoted string still belong to the expression.
std::optional<ExecutionForm> execution(const std::string& text, const Source& at) {
    if (text.empty() || text.front() != '!') return {};

    std::vector<std::size_t> offsets;
    const auto words = tokens(text, at, &offsets);
    if (words.front() != "!") return {};

    auto end = words.size();
    std::string result;
    if (end >= 4 && words[end - 3] == "-" && words[end - 2] == ">" &&
        offsets[end - 3] + 1 == offsets[end - 2]) {
        result = words.back();
        if (!identifier(result)) at.fail("expected a result name after ->", "InvalidDeclaration");
        end -= 3;
    }
    if (end <= 1) at.fail("expected an action after !", "MalformedExpression");

    const auto length = offsets[end - 1] + words[end - 1].size() - offsets[1];
    return ExecutionForm{{at, "->", text.substr(offsets[1], length), {}}, std::move(result)};
}

Slot Parser::positionOrHole() {
    if (peek() != "_") return primary(false);

    ++pos;
    return add(Kind::hole, "_");
}

Slot Parser::specification() {
    const auto offset = offsets.at(pos - 1);
    const auto head = peek();
    if (head.empty()) binding.at.fail("expected an operation after [");
    const auto name = head.front() == '@' ? head.substr(1) : head;
    if (!addressPath(name) || name == "_") binding.at.fail("expected an operation after [");

    ++pos;
    const auto root = name.substr(0, name.find('.'));
    const auto action = scope.count(root) ? operand(name, false) : reference(name);
    record(pos - 1, action);

    std::vector<Slot> arguments{action};
    while (peek() != "]") {
        if (pos == words.size()) binding.at.fail("expected ] after action inputs");
        arguments.push_back(positionOrHole());
    }

    const auto end = offsets[pos++] + 1;
    return add(Kind::application, binding.value.substr(offset, end - offset), std::move(arguments), "Application");
}

} // namespace strix::expression
