// Find call and argument boundaries for functions and host operations.
#include "frontend/expressions/parser.hpp"
#include "standard/library.hpp"

namespace strix::expression {

Slot Parser::call(const std::string& word, bool application) {
    std::vector<Slot> arguments;
    if (application) {
        const auto* operation = library::find(word);
        // A separated prefix attached to its operand can start a call argument.
        const auto prefixedArgument = [&] {
            if (pos + 1 >= words.size()) return false;
            if (operation && arguments.size() >= operation->signature.parameters.size()) return false;

            const auto previous = offsets[pos - 1] + words[pos - 1].size();
            if (previous == offsets[pos] || offsets[pos] + 1 != offsets[pos + 1]) return false;

            if (peek() == "+") return words[pos + 1] == "(";
            return peek() == "-" && digits(words[pos + 1]);
        };
        while (argument() || prefixedArgument()) arguments.push_back(primary(false));
    }
    return add(Kind::call, word, std::move(arguments));
}

bool argumentStart(const std::string& token) {
    return !token.empty() && !infix(token) && token != ")" && token != "|" && token != "=" &&
           token != "." && token != ".." && token != "]" && token != "=>" && token.front() != '?';
}

bool Parser::argument() const {
    return argumentStart(peek());
}

// Host operations receive ordinary application operands. The parser owns their boundaries.
std::vector<std::string> operands(const Binding& source, const Symbols& symbols) {
    Function function;
    const Scope scope{{"_", 0}};
    Parser parser{function, scope, symbols, source};
    if (parser.words.size() > 256) source.at.fail("expression too long");

    std::vector<std::string> result;
    while (parser.pos < parser.words.size()) {
        const auto first = parser.offsets[parser.pos];
        parser.primary(false);
        const auto last = parser.pos - 1;
        const auto end = parser.offsets[last] + parser.words[last].size();
        result.push_back(source.value.substr(first, end - first));
    }
    return result;
}

} // namespace strix::expression
