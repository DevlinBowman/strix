// Group a flat sequence by the shape of each expression. Each conditional
// consumes three clauses and a branch with local bindings ends at its result.
#include "frontend/expressions/parse.hpp"

#include <utility>

namespace strix::expression {

struct Lines {
    std::vector<Binding> lines;
    std::size_t pos = 0;

    bool next(const std::string& key) const {
        return pos < lines.size() && lines[pos].key == key;
    }

    Binding take(std::size_t depth) {
        auto entry = std::move(lines[pos++]);
        if (!entry.value.empty() || entry.ordered) return entry;
        if (depth >= 64) entry.at.fail("expression blocks too deeply nested");

        if (next("if")) {
            for (const auto* key : {"if", "then", "else"}) {
                if (!next(key)) entry.at.fail(std::string("expected ") + key + " : in conditional");
                entry.entries.push_back(take(depth + 1));
            }
            return entry;
        }

        if (entry.key == "->") return entry;
        while (pos < lines.size() && !next("then") && !next("else")) {
            entry.entries.push_back(take(depth + 1));
            if (entry.entries.back().key == "->") return entry;
        }
        entry.at.fail("expected -> to finish " + entry.key);
    }
};

void group(std::vector<Binding>& bindings) {
    Lines input{std::move(bindings)};
    bindings.clear();
    while (input.pos < input.lines.size()) bindings.push_back(input.take(0));
}

} // namespace strix::expression
