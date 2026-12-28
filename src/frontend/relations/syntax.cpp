// Recognize arrows only in binding position. Function results, quoted text
// and ordinary table entries retain their existing grammar.
#include "frontend/relations/syntax.hpp"

#include <sstream>

namespace strix {

// A qualified identity may contain dots. Leave at least the final field
// for the relationship and keep the original spelling of shared zones.
std::string relationshipRoot(const std::string& left, const Source& at,
                             const std::function<Address(const std::string&)>& resolve) {
    const auto split = left.find('.');
    if (split == std::string::npos || split == 0 || split + 1 == left.size()) {
        at.fail("expected source.relationship", "InvalidOperand", Phase::runtime);
    }
    if (left.front() != '@' && left.front() != '^') return left.substr(0, split);

    const auto prefix = left.substr(1, left.rfind('.') - 1);
    const auto origin = resolve(prefix);
    if (origin.kind == Address::Kind::unresolved) return left.substr(0, split);

    auto length = prefix.size();
    for (const auto& field : origin.fields) length -= field.size() + 1;
    return left.substr(0, length + 1);
}

std::optional<Binding> relationBinding(const Source& at, const std::string& text) {
    std::istringstream input(text);
    std::string left, op, right;
    if (!(input >> left >> op) || (op != "->" && op != "<-" && op != "<->")) return {};

    std::getline(input >> std::ws, right);
    if (right.empty()) at.fail("expected a relationship destination");
    if (right.front() != '"' && right.find_first_of(" \t") != std::string::npos) {
        at.fail("expected a relationship destination");
    }
    if (op == "<-") std::swap(left, right);

    Binding result{at, left, right, {}};
    result.arrow = op == "<->" ? op : "->";
    return result;
}

bool externalBinding(const std::string& text) {
    std::istringstream input(text);
    std::string left, op;
    if (!(input >> left >> op)) return false;
    if (op == "->" || op == "<-" || op == "<->") return true;

    return op == ":" && left.find('.') != std::string::npos;
}

} // namespace strix
