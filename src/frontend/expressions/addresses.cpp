// Resolve named paths first, then let positional reads continue through fields on the selected item.
#include "frontend/expressions/parser.hpp"
#include "standard/library.hpp"

namespace strix::expression {

Slot Parser::positions(Slot source) {
    while (peek() == ".") {
        source = position(source);
        const auto fields = peek();
        if (fields.size() < 2 || fields.front() != '.' || fields == "..") continue;
        if (!addressPath(fields.substr(1), true)) binding.at.fail("expected a field after position");

        ++pos;
        source = path(source, fields, 1);
    }
    return source;
}

Slot Parser::position(Slot source) {
    ++pos;
    const bool grouped = peek() == "(";
    if (grouped) ++pos;
    const bool negative = peek() == "-" && pos + 1 < words.size() && digits(words[pos + 1]);
    if (!grouped && !negative && !digits(peek())) binding.at.fail("expected a position or (expression) after .");

    std::vector<Slot> inputs{source};
    inputs.push_back(grouped ? read() : primary(false));
    if (peek() == "..") {
        ++pos;
        inputs.push_back(grouped ? read() : primary(false));
    }

    if (grouped) {
        if (peek() != ")") binding.at.fail("expected ) after position");
        ++pos;
    }
    return add(Kind::index, "@", std::move(inputs));
}

Slot Parser::reference(const std::string& name) {
    const auto local = [&](const std::string& root) {
        const auto binding = scope.find(root);
        return binding != scope.end() && binding->second != function.subject;
    };
    const auto address = symbols.address(name, local);
    const auto& root = address.root;

    Slot slot;
    switch (address.kind) {
    case Address::Kind::local:
        slot = scope.at(root);
        break;
    case Address::Kind::instance:
        slot = add(Kind::instance, root, {}, symbols.find("; " + root)->instanceOf);
        break;
    case Address::Kind::definition: {
        const auto native = library::identity(root);
        const auto& name = native ? native->name : root;
        slot = add(Kind::reference, name, {}, name);
        break;
    }
    case Address::Kind::unresolved:
        slot = add(Kind::reference, root);
        break;
    }

    for (const auto& field : address.fields) {
        slot = member(slot, field);
        function.nodes[slot].addressed = true;
    }
    return slot;
}

Slot Parser::member(Slot slot, const std::string& field) {
    return add(field == "^" ? Kind::parent : Kind::field, field, {slot});
}

Slot Parser::path(Slot slot, const std::string& word, std::size_t start) {
    while (true) {
        const auto dot = word.find('.', start);
        slot = member(slot, word.substr(start, dot - start));
        if (dot == std::string::npos) return slot;

        start = dot + 1;
    }
}

} // namespace strix::expression
