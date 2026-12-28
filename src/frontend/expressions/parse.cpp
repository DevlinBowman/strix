// Function application binds tighter than infix operators. Parentheses make
// nested calls unambiguous without needing to know a future callee's arity.
#include "standard/library.hpp"
#include "frontend/expressions/parser.hpp"
#include "language/values.hpp"

#include <utility>

namespace strix::expression {

static int precedence(const std::string& op) {
    if (op == "or") return 1;
    if (op == "and") return 2;
    if (op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op == ">=") return 3;
    if (op == "+" || op == "-") return 4;
    if (op == "*" || op == "/" || op == "%") return 5;
    return 0;
}

bool infix(const std::string& token) {
    return precedence(token) != 0;
}

bool Parser::digits(const std::string& text) {
    return !text.empty() && text.find_first_not_of("0123456789") == std::string::npos;
}

Slot Parser::read(int minimum) {
    auto left = projections(primary(true));
    while (precedence(peek()) >= minimum) {
        const auto op = words[pos++];
        const auto right = read(precedence(op) + 1);
        left = add(Kind::binary, op, {left, right});
    }
    if (minimum == 1 && peek() == "=>") {
        ++pos;
        const auto right = read();
        return add(Kind::successor, "=>", {left, right});
    }
    return left;
}

Slot Parser::primary(bool application) {
    if (pos == words.size()) binding.at.fail("expected an expression");
    const auto word = words[pos++];
    if (library::output(word)) binding.at.fail(word + " is an inspection statement, expected a value");
    if (word == "[") return positions(specification());
    if (word == "?") return inquiry();
    if (word == "!") binding.at.fail("execution is only allowed as a command");
    if (word == "+") {
        if (peek() != "(") binding.at.fail("expected ( after +");
        ++pos;
        std::vector<Slot> items;
        if (peek() != ")") {
            while (true) {
                items.push_back(read());
                if (peek() != "|") break;
                ++pos;
            }
        }
        if (peek() != ")") binding.at.fail("expected | or ) in ordered value");
        ++pos;
        return positions(add(Kind::ordered, "+", std::move(items), "+"));
    }
    if (word == "(") {
        const auto inner = read();
        if (peek() != ")") binding.at.fail("expected )");
        ++pos;
        return positions(inner);
    }

    if (word == "#") return add(Kind::unary, "#", {primary(false)}, "Integer");
    if (word == "-" && digits(peek())) return integer("-" + words[pos++]);
    if (word == "-" || word == "not") return add(Kind::unary, word, {primary(true)});
    if (digits(word)) return integer(word);
    if (word == "true" || word == "false") return add(Kind::literal, word, {}, "Boolean");
    if (word.front() == '"') return add(Kind::literal, word, {}, "String");
    const auto token = pos - 1;
    const auto slot = operand(word, application);
    const auto value = positions(slot);
    const bool indirect = application && argument() && function.nodes[value].kind != Kind::call;
    record(token, slot, indirect);
    if (!indirect) return value;

    const auto use = call(word, true);
    function.nodes[use].callee = value;
    return use;
}

Slot Parser::operand(const std::string& word, bool application) {
    if (library::qualified(word)) {
        const auto* operation = library::find(word);
        if (!operation) binding.at.fail("unknown standard operation " + word);
        return call(operation->signature.name, application);
    }

    const auto subject = function.subject;
    if (word.front() == '@' && addressPath(word.substr(1))) {
        return reference(word.substr(1));
    }
    if (subject && word.front() == '^' && addressPath(word, true)) {
        return path(*subject, word, 0);
    }
    if (subject && word.front() == '^' && symbol(word.substr(1))) {
        // The host supplies a predicate's named tests as deferred Boolean
        // inputs. Repeated uses share the same slot and evaluation.
        if (function.output != "Boolean") binding.at.fail("expected a predicate for " + word);
        for (const auto& input : function.parameters) {
            if (function.nodes[input.slot].text == word) return input.slot;
        }

        const auto slot = add(Kind::input, word, {}, "Boolean");
        function.parameters.push_back({slot, false, false});
        return slot;
    }
    if (scope.count("_")) {
        const auto item = word.front() == '@' ? word.substr(1) : word;
        if (item == "_") return scope.at("_");
        if (item.compare(0, 2, "_.") == 0 && addressPath(item.substr(2), true)) {
            return path(scope.at("_"), item, 2);
        }
    }
    if (!symbol(word) || precedence(word)) binding.at.fail("unexpected token " + word);

    auto dot = word.rfind('.');
    auto local = scope.find(word);
    if (local != scope.end()) return local->second;
    while (dot != std::string::npos) {
        local = scope.find(word.substr(0, dot));
        if (local != scope.end()) return path(local->second, word, dot + 1);
        dot = word.rfind('.', dot - 1);
    }

    // In a subject's scope, an unqualified operand is a field. An
    // application still introduces its callee on first use.
    if (subject && (!application || !argument())) return path(*subject, word, 0);

    if (peek() == ".") return reference(word);
    if (word.find('.') != std::string::npos) {
        const auto address = symbols.address(word);
        if (!address.fields.empty()) return reference(word);
    }
    return call(word, application);
}

Slot Parser::integer(const std::string& text) {
    number(text, binding.at);
    return add(Kind::literal, text, {}, "Integer");
}

Slot parse(Function& function, const Scope& scope, const Symbols& symbols, const Binding& binding,
           std::optional<Slot>* assignment) try {
    Parser parser{function, scope, symbols, binding};
    if (parser.words.size() > 256) binding.at.fail("expression too long");

    // A caller accepting a write can designate a destination at the outer
    // boundary. Only the right side supplies the value for evaluation.
    auto result = parser.read();
    if (assignment && parser.peek() == "=") {
        *assignment = result;
        ++parser.pos;
        result = parser.read();
    }

    if (!parser.peek().empty()) binding.at.fail("unexpected token " + parser.peek());
    return result;
} catch (Failure& failure) {
    auto& finding = failure.diagnostic;
    finding = Diagnostic{"MalformedExpression", Phase::reader, {symbols.layer, {}, binding.at}, finding.detail};
    symbols.explain(finding, function.name, binding.key);
    throw;
}

} // namespace strix::expression
