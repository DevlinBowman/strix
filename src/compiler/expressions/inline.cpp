// Apply the ordinary binder and linker to requests without modifying the compiled rulebook.
#include "compiler/expressions/inline.hpp"
#include "compiler/expressions/functions.hpp"

#include <utility>

namespace strix {

static expression::Function linked(const Rulebook& rules, Symbols& symbols, expression::Function body) {
    const auto name = body.name;
    Functions queries;
    queries.emplace(name, std::move(body));
    linkExpressions(queries, rules.functions, rules.catalog, symbols);
    symbols.require(name);
    return std::move(queries.at(name));
}

expression::Function compileValue(const Rulebook& rules, const Binding& entry,
                                  const std::vector<Binding>& fields) {
    auto symbols = rules.symbols;
    symbols.declareQuery("<expression>");
    auto body = bindExpression(symbols, "<expression>", {}, {}, entry, {}, fields);
    return linked(rules, symbols, std::move(body));
}

expression::Function compilePredicate(const Rulebook& rules, Symbols& symbols, const std::string& selector,
                                      const std::string& model, const Binding& filter,
                                      const std::vector<Binding>& inputs) {
    // Keep inferred requirements local to this query. The compiled body
    // runs with the world's normal functions, membership and field lookup.
    if (selector == "_" || selector == "..") symbols.declareQuery(selector);
    const Binding item{filter.at, "_", "^" + selector, {}};
    auto body = bindExpression(symbols, selector, item, model, filter, "Boolean", inputs);
    if (selector == "..") body.parameters.front().live = false;
    for (std::size_t i = 1 + inputs.size(); i < body.parameters.size(); ++i) {
        const auto& node = body.nodes[body.parameters[i].slot];
        if (selector == "..") filter.at.fail("membership requires a live instance", "InvalidOperand", Phase::runtime);
        rules.selection(node.text.substr(1));
    }

    return linked(rules, symbols, std::move(body));
}

} // namespace strix
