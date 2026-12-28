// Share the token cursor and expression graph between application and address parsing.
#pragma once

#include "frontend/expressions/parse.hpp"

namespace strix::expression {

struct Parser {
    Function& function;
    const Scope& scope;
    const Symbols& symbols;
    const Binding& binding;
    std::vector<std::size_t> offsets = {};
    std::vector<std::string> words = tokens(binding.value, binding.at, &offsets);
    std::size_t pos = 0;

    std::string peek() const {
        return pos < words.size() ? words[pos] : "";
    }

    Slot add(Kind kind, const std::string& text, std::vector<Slot> inputs = {}, std::string type = {}) {
        function.nodes.push_back({binding.at, binding.key, kind, text, std::move(inputs), std::move(type)});
        return function.nodes.size() - 1;
    }

    void record(std::size_t token, Slot slot, bool indirectCall = false) {
        const auto& at = binding.at;
        const auto offset = at.valueColumn + offsets[token];
        function.occurrences.push_back({at.line, offset, words[token].size(), slot, indirectCall});
    }

    Slot read(int minimum = 1);
    Slot primary(bool application);
    Slot operand(const std::string& word, bool application);
    Slot specification();
    Slot inquiry();
    Slot projections(Slot source);
    Slot positionOrHole();
    Slot call(const std::string& word, bool application);
    bool argument() const;
    Slot integer(const std::string& text);
    static bool digits(const std::string& text);

    Slot positions(Slot source);
    Slot position(Slot source);
    Slot reference(const std::string& name);
    Slot member(Slot slot, const std::string& field);
    Slot path(Slot slot, const std::string& word, std::size_t start);
};

} // namespace strix::expression
