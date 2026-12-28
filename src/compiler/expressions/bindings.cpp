// Give all bindings in a block names before reading any expressions. A branch
// can see its enclosing scope, while its own bindings stay inside the branch.
#include "standard/library.hpp"
#include "compiler/expressions/functions.hpp"
#include "frontend/expressions/parse.hpp"
#include "language/values.hpp"

#include <set>
#include <utility>

namespace strix::expression {

static std::string typeName(const std::string& token, const Source& at) {
    if (token == "_") return {};
    if (token.empty() || token.front() != '^' || !symbol(token.substr(1))) at.fail("expected ^Type or _");
    return token.substr(1);
}

static bool keyword(const std::string& name) {
    return name == "if" || name == "then" || name == "else" || name == "and" ||
           name == "or" || name == "not" || name == "true" || name == "false" || name == "S";
}

static void parameter(Function& function, const Binding& entry, const std::string& name,
                      const std::string& type, bool live) {
    const auto slot = function.nodes.size();
    function.nodes.push_back({entry.at, name, Kind::input, name, {}, type});
    function.parameters.push_back({slot, live, type.empty()});
}

class Bindings {
public:
    Bindings(Function& function, Symbols& symbols) : function(function), symbols(symbols) {}

    Slot block(const std::vector<Binding>& entries, Scope scope, const Source& at, bool root = false) {
        const Binding* result = nullptr;
        std::set<std::string> names;
        std::vector<std::pair<Slot, const Binding*>> locals;
        for (const auto& entry : entries) {
            if (entry.key == "->") {
                if (result) entry.at.fail("duplicate -> in " + function.name);
                result = &entry;
                continue;
            }

            const bool live = entry.key.find("; ") == 0 || entry.key.find(";\t") == 0;
            const auto name = live ? entry.key.substr(entry.key.find_first_not_of(" \t", 1)) : entry.key;
            if (!identifier(name) || keyword(name)) entry.at.fail("invalid binding " + entry.key);
            if (!names.insert(name).second) entry.at.fail("duplicate binding " + name);

            const auto slot = function.nodes.size();
            scope[name] = slot;
            const bool input = entry.value == "_" || (entry.value.find('^') == 0 && !library::qualified(entry.value));
            if (input) {
                if (!root) entry.at.fail("parameters belong to the function");
                const auto type = typeName(entry.value, entry.at);
                if (live && primitive(type)) entry.at.fail("a live input needs a definition or _");
                parameter(function, entry, name, entry.ordered ? "+" + type : type, live);
                symbols.reference(function.name, entry.key, entry.value, entry.at);
            } else {
                if (live) entry.at.fail("expected ; name : ^Type or ; name : _");
                function.nodes.push_back({entry.at, name, Kind::local, name});
                locals.emplace_back(slot, &entry);
            }
        }

        for (const auto& [slot, entry] : locals) {
            const auto source = value(*entry, scope);
            function.nodes[slot].inputs.push_back(source);
        }
        if (!result) return missing(at);
        return value(*result, scope);
    }

private:
    Function& function;
    Symbols& symbols;

    Slot missing(const Source& at) {
        symbols.block(function.name, "needs ->", at, "->", "MissingRequirement");
        function.nodes.push_back({at, "->", Kind::missing, "->"});
        return function.nodes.size() - 1;
    }

    Slot value(const Binding& entry, const Scope& scope) {
        if (entry.ordered) {
            std::vector<Slot> items;
            for (auto row : entry.entries) {
                row.key = entry.key;
                items.push_back(parse(function, scope, symbols, row));
            }
            function.nodes.push_back({entry.at, entry.key, Kind::ordered, "+", std::move(items), "+"});
            return function.nodes.size() - 1;
        }
        if (!entry.value.empty()) return parse(function, scope, symbols, entry);
        if (entry.entries.empty()) {
            if (entry.key == "->") return missing(entry.at);
            entry.at.fail("missing value for " + entry.key);
        }

        const auto& parts = entry.entries;
        if (parts.front().key != "if") return block(parts, scope, entry.at);
        if (parts.size() != 3 || parts[1].key != "then" || parts[2].key != "else") {
            entry.at.fail("expected if, then and else");
        }
        const auto test = value(parts[0], scope);
        const auto yes = value(parts[1], scope);
        const auto no = value(parts[2], scope);
        function.nodes.push_back({entry.at, entry.key, Kind::choice, "if", {test, yes, no}});
        return function.nodes.size() - 1;
    }
};

} // namespace strix::expression

namespace strix {

// A clause takes its subject first. A standalone expression has only explicit inputs.
// Keep the enclosing name and site for diagnostics and dependency discovery.
expression::Function bindExpression(const Symbols& symbols,
                                    const std::string& owner, const Binding& context,
                                    const std::string& type, const Binding& body, const std::string& result,
                                    const std::vector<Binding>& inputs,
                                    bool writes) {
    expression::Function function;
    function.name = owner;
    function.at = body.at;
    function.output = result;
    expression::Scope scope;
    if (!context.key.empty()) {
        function.subject = 0;
        expression::parameter(function, context, context.key, type, !primitive(type));
        scope.emplace(context.key, *function.subject);
        if (!writes) scope.emplace("_", *function.subject);
    }

    for (const auto& input : inputs) {
        const auto type = expression::typeName(input.value, input.at);
        if (writes && !primitive(type) && !input.live) input.at.fail("expected a scalar or ; live input");
        const bool capture = context.key.empty() && (symbol(input.key) || input.key == "_");
        if ((!capture && !identifier(input.key)) || expression::keyword(input.key)) {
            input.at.fail("invalid input " + input.key);
        }

        const auto slot = function.nodes.size();
        if (!scope.emplace(input.key, slot).second) input.at.fail("duplicate input " + input.key);
        expression::parameter(function, input, input.key, input.ordered ? "+" + type : type, input.live);
    }

    if (!writes) {
        function.result = expression::parse(function, scope, symbols, body);
        return function;
    }
    if (body.expressionRows) {
        expression::orderedChange(function, scope, symbols, body);
        return function;
    }

    const auto mutation = [&](const Binding& row) {
        std::optional<expression::Slot> field;
        const auto result = expression::parse(function, scope, symbols, row, &field);

        const auto& node = function.nodes[result];
        const bool assignment = field.has_value();
        if (!assignment && node.kind == expression::Kind::binary && (node.text == "+" || node.text == "-")) {
            field = node.inputs.front();
        }
        if (!field) row.at.fail("expected field = value, field + amount or field - amount");
        function.mutations.push_back({*field, result, assignment});
    };

    if (body.entries.empty()) mutation(body);
    for (auto row : body.entries) {
        row.key = body.key;
        mutation(row);
    }
    return function;
}

Functions readFunctions(const Declarations& definitions, Symbols& symbols) {
    Functions functions;
    for (const auto& [name, item] : definitions) {
        if (item.result.empty()) continue;

        if (expression::keyword(name)) item.at.fail("invalid function name " + name);
        auto& function = functions[name];
        function.name = name;
        function.at = item.at;
        const bool ordered = item.result.front() == '+';
        const auto result = ordered ? item.result.substr(2) : item.result;
        function.output = expression::typeName(result, item.at);
        if (ordered) function.output.insert(0, "+");
        symbols.reference(name, "->", result, item.at);

        expression::Bindings bindings(function, symbols);
        function.result = bindings.block(item.bindings, {}, item.at, true);
    }
    return functions;
}

} // namespace strix
