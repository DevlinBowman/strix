// Propagate constraints over binding and call edges until no new types are
// known. An open slot can stay open. Callers never specialize a shared callee.
#include "discovery/expressions/discover.hpp"
#include "standard/library.hpp"
#include "compiler/expressions/functions.hpp"
#include "language/values.hpp"

namespace strix::expression {

class Inference {
public:
    Inference(const Functions& functions, const Catalog& catalog, Symbols& symbols)
        : functions(functions), catalog(catalog), symbols(symbols) {}

    bool visit(Function& function, bool withSchema) {
        changed = false;
        owner = function.name;

        auto& output = function.nodes[function.result];
        if (!function.action()) require(output, function.output);
        for (const auto& mutation : function.mutations) {
            require(function.nodes[mutation.result], function.nodes[mutation.destination].type);
        }
        for (auto& node : function.nodes) {
            const auto& inputs = node.inputs;
            if (node.kind == Kind::local) {
                unify(node, function.nodes[inputs[0]]);
            } else if (node.kind == Kind::choice) {
                require(function.nodes[inputs[0]], "Boolean");
                auto& yes = function.nodes[inputs[1]];
                auto& no = function.nodes[inputs[2]];
                if (node.type.empty()) {
                    if (yes.type == no.type || no.type.empty()) require(node, yes.type);
                    if (yes.type.empty()) require(node, no.type);
                }
                require(yes, node.type);
                require(no, node.type);
                if (primitive(yes.type) && primitive(no.type)) unify(yes, no);
            } else if (node.kind == Kind::successor) {
                require(function.nodes[inputs[0]], "Application");
                unify(node, function.nodes[inputs[1]]);
            } else if (node.kind == Kind::projection && node.text == "?value") {
                unify(node, function.nodes[inputs[0]]);
            } else if (node.kind == Kind::inquiry && node.text == "?") {
                auto& subject = function.nodes[inputs[0]];
                if (!subject.type.empty() && subject.type != "Boolean") require(subject, "Application");
            } else if (node.kind == Kind::ordered && node.type.size() > 1) {
                const auto element = node.type.substr(1);
                for (const auto input : inputs) require(function.nodes[input], element);
            } else if (node.kind == Kind::index) {
                const auto& source = function.nodes[inputs.front()].type;
                for (std::size_t i = 1; i < inputs.size(); ++i) require(function.nodes[inputs[i]], "Integer");
                if (source == "String") require(node, source);
                if (source.find('+') == 0) require(node, inputs.size() == 3 ? source : source.substr(1));
            } else if (node.kind == Kind::binary || node.kind == Kind::unary) {
                operation(function, node, withSchema);
            } else if (node.kind == Kind::parent && withSchema) {
                parent(function, node);
            } else if (node.kind == Kind::field && withSchema) {
                field(node, function.nodes[inputs[0]]);
            } else if (node.kind == Kind::call) {
                call(function, node);
            }
        }

        // A row may supply one request or a computed sequence. First let
        // the expression establish its cardinality, then check its elements.
        for (const auto& step : function.steps) {
            auto& result = function.nodes[step.result];
            if (result.type.empty() && !withSchema) continue;

            const bool many = step.acceptance == Step::first || result.type.find('+') == 0;
            require(result, many ? "+Application" : "Application");
        }

        for (const auto& parameter : function.parameters) {
            const auto& node = function.nodes[parameter.slot];
            if (parameter.live && primitive(node.type)) problem(node, node.text + " requires a live instance");
        }

        if (!function.action() && function.output.empty() && !output.type.empty()) {
            function.output = output.type;
            changed = true;
        }
        return changed;
    }

private:
    const Functions& functions;
    const Catalog& catalog;
    Symbols& symbols;
    std::string owner;
    bool changed = false;

    void problem(const Node& node, const std::string& message, const std::string& type = "IncompatibleType") {
        if (!symbols.find(owner)->issue) {
            symbols.block(owner, message, node.at, node.site, type);
        }
    }

    void require(Node& node, const std::string& type) {
        if (type.empty() || node.type == type) return;
        if (type == "+" && node.type.find('+') == 0) return;
        if (node.type.empty() || (node.type == "+" && type.front() == '+')) {
            node.type = type;
            changed = true;
        } else if (!catalog.is(node.type, type)) {
            problem(node, "expected " + library::annotation(type) + " for " + node.text +
                          ", got " + library::annotation(node.type));
        }
    }

    void unify(Node& destination, Node& source) {
        if (destination.type.empty()) require(destination, source.type);
        require(source, destination.type);
    }

    void operation(Function& function, Node& node, bool withSchema) {
        const auto& op = node.text;
        if (op == "#") return;
        if (op == "+") {
            auto& left = function.nodes[node.inputs.front()];
            auto& right = function.nodes[node.inputs.back()];
            if (left.type.find('+') == 0 || node.type.find('+') == 0) {
                require(node, "+");
                if (node.type.front() != '+') return;

                require(left, node.type);
                if (node.type.size() > 1 && !right.type.empty()) {
                    const bool sequence = right.type.front() == '+';
                    require(right, sequence ? node.type : node.type.substr(1));
                }
                return;
            }

            if (left.type.empty() && node.type.empty()) {
                if (right.type.find('+') == 0) {
                    require(left, "+");
                    require(node, "+");
                    return;
                }

                // Wait for the field schema before inferring a missing requirement.
                // An open parameter or indexed item can still be an ordered value.
                if (!withSchema || left.kind != Kind::field) return;
                if (right.type != "Integer" && right.type != "String") return;
            }

            const auto type = left.type == "String" || node.type == "String" ||
                              (left.type.empty() && right.type == "String") ? "String" : "Integer";
            require(node, type);
            require(left, type);
            require(right, type);
            return;
        }
        if (op == "==" || op == "!=") {
            require(node, "Boolean");
            auto& left = function.nodes[node.inputs[0]];
            auto& right = function.nodes[node.inputs[1]];
            if (primitive(left.type) || primitive(right.type)) unify(left, right);
            return;
        }

        const bool logical = op == "not" || op == "and" || op == "or";
        const bool compare = op == "<" || op == ">" || op == "<=" || op == ">=";
        require(node, logical || compare ? "Boolean" : "Integer");
        for (const auto input : node.inputs) require(function.nodes[input], logical ? "Boolean" : "Integer");
    }

    void parent(const Function& function, Node& node) {
        const auto input = node.inputs.front();
        const auto& base = function.nodes[input];
        if (primitive(base.type)) {
            problem(node, "cannot follow ^ on ^" + base.type);
            return;
        }

        if (base.kind == Kind::reference && catalog.definitions().count(base.text)) {
            const auto& type = catalog.definition(base.text).parent;
            if (type.empty()) problem(node, "no parent on @" + base.text);
            else if (node.type.empty()) require(node, type);
            return;
        }

        if (!node.type.empty()) return;
        if (base.kind == Kind::instance) require(node, base.type);
        for (const auto& parameter : function.parameters) {
            if (parameter.slot == input && parameter.live) require(node, base.type);
        }
    }

    void field(Node& node, const Node& subject) {
        if (subject.type.find('+') == 0) {
            require(node, subject.type.substr(1));
            return;
        }
        if (primitive(subject.type)) {
            problem(node, "cannot read " + node.text + " on ^" + subject.type);
            return;
        }
        if (!node.type.empty()) return;

        const auto contract = catalog.read(subject.type, node.text, {}, subject.mayBeLive());
        if (contract.evidence == Evidence::satisfied) require(node, contract.type);
    }

    void call(Function& function, Node& node) {
        const auto& name = function.callName(node);
        if (name.empty()) return;

        const auto* native = library::find(name);
        const auto found = functions.find(name);
        if (!native && found == functions.end()) return;

        const auto& callee = native ? native->signature : found->second;
        if (callee.parameters.size() != node.inputs.size()) {
            problem(node, callee.arityError(), "InvalidArity");
            return;
        }

        if (node.type.empty()) require(node, callee.output);
        const bool ordered = node.type.find('+') == 0 && callee.output.find('+') == 0;
        const bool generic = ordered && (callee.output == "+" || node.type == "+");
        if (!generic && !callee.output.empty() && callee.output != node.type && !catalog.is(callee.output, node.type)) {
            problem(node, node.text + " produces " + library::annotation(callee.output) +
                          ", expected " + library::annotation(node.type));
        }
        for (std::size_t i = 0; i < node.inputs.size(); ++i) {
            const auto& parameter = callee.parameters[i];
            require(function.nodes[node.inputs[i]], callee.nodes[parameter.slot].type);
        }
    }
};

} // namespace strix::expression

namespace strix {

void linkFunctions(Functions& functions, const Catalog& catalog, Symbols& symbols) {
    linkExpressions(functions, functions, catalog, symbols);
}

void linkExpressions(Functions& bodies, const Functions& functions, const Catalog& catalog, Symbols& symbols) {
    expression::Inference inference(functions, catalog, symbols);

    // First extract what the expressions require. Only then use a schema
    // to fill remaining gaps, so a wrong field cannot erase its requirement.
    for (const bool withSchema : {false, true}) {
        bool changed = true;
        while (changed) {
            changed = false;
            for (auto& [name, function] : bodies) {
                if (inference.visit(function, withSchema)) changed = true;
            }
        }
    }

    expression::discover(bodies, functions, catalog, symbols);
}

} // namespace strix
