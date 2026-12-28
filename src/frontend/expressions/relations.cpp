// Parse relationship endpoints and projections into the same expression graph as ordinary calls.
#include "frontend/expressions/parser.hpp"
#include "frontend/relations/syntax.hpp"
#include "language/values.hpp"

namespace strix::expression {

// Source and target may denote contracts in exactly the places accepted
// by a session question. A local can also supply either endpoint as data.
Slot Parser::inquiry() {
    if (pos + 2 >= words.size() || words[pos + 1] != "-" || words[pos + 2] != ">") {
        return add(Kind::inquiry, "?", {primary(false)});
    }

    const auto left = words[pos];
    const auto root = relationshipRoot(left, binding.at, [&](const auto& prefix) {
        return symbols.address(prefix, [&](const auto& key) { return scope.count(key); });
    });
    const auto path = left.substr(root.size() + 1);
    if (!symbol(path) && path != "_") binding.at.fail("expected a relationship name");

    const auto endpoint = [&](const std::string& name) {
        if (name == "_") return add(Kind::hole, "_");
        if (name.front() != '^') return operand(name, false);
        if (!symbol(name.substr(1))) binding.at.fail("expected a contract name");

        return add(Kind::contract, name.substr(1));
    };

    pos += 3;
    const auto source = endpoint(root);
    const auto destination = [&]() {
        const auto word = peek();
        if (word.find('^') == 0) return endpoint(words[pos++]);
        // A predicate's implicit subject still supplies unqualified fields.
        if (!function.subject && !scope.count(word) && word != "_" && literalType(word) == "Atom") {
            ++pos;
            return add(Kind::literal, word, {}, "Atom");
        }
        return positionOrHole();
    };
    const auto target = destination();
    return add(Kind::relation, path, {source, target});
}

Slot Parser::projections(Slot source) {
    while (pos < words.size()) {
        const auto& word = words[pos];
        if (word == "?count") {
            ++pos;
            source = add(Kind::unary, "#", {source}, "Integer");
        } else if (applicationQuery(word)) {
            ++pos;
            source = positions(add(Kind::inquiry, word, {source}));
        } else if (word == "?has") {
            ++pos;
            if (!identifier(peek())) binding.at.fail("expected a field after ?has");

            const auto key = add(Kind::literal, words[pos++], {}, "Atom");
            source = add(Kind::projection, word, {source, key}, "Boolean");
        } else if (word == "?key" || word == "?owner" || word == "?type" ||
                   word == "?concept" || word == "?value" || word == "?id") {
            ++pos;
            source = add(Kind::projection, word, {source}, word == "?key" ? "Atom" : "");
        } else {
            break;
        }
    }
    return source;
}

} // namespace strix::expression
