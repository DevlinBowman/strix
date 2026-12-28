// Trace the selector to the subject's schema before binding the expression.
// Even an unresolved subject can receive requirements from its uses.
#include "compiler/expressions/functions.hpp"
#include "compiler/rules/link.hpp"

#include <set>
#include <utility>

namespace strix::compiler {

// A list widens eligibility. The expression still has one subject schema.
struct Sources {
    const Rulebook& rules;
    std::map<std::string, std::string> bases;
    std::set<std::string> active;

    std::string resolve(const std::string& name, const Source& at) {
        const auto cached = bases.find(name);
        if (cached != bases.end()) return cached->second;

        if (rules.peerGroup(name)) at.fail("expected a state of " + name + ", got ^" + name);
        if (!rules.performs(name, strata::Effect::membership)) {
            if (!rules.catalog.instantiable(name) && rules.symbols.problem(name).empty()) {
                at.fail("expected a selector, got ^" + name);
            }
            return name;
        }

        if (!active.insert(name).second) {
            const auto& type = rules.declaration(name).parent;
            at.fail("cyclic " + type + " ^" + name);
        }

        const auto base = subject(required(rules.declaration(name), rules.role(name).subject));
        bases.emplace(name, base);
        active.erase(name);
        return base;
    }

    std::string subject(const Binding& parent) {
        std::string base;
        std::string unresolved;
        for (const auto& name : parent.references) {
            const auto type = resolve(name, parent.at);
            if (!rules.catalog.instantiable(type)) {
                unresolved = type;
                continue;
            }
            if (!base.empty() && base != type) parent.at.fail("different subjects in " + parent.value);
            base = type;
        }
        return base.empty() ? unresolved : base;
    }
};

// Follow both the source and any tests inside its predicate. A cycle through
// a test leaves the selector incomplete, even if its source alone is valid.
static void checkTests(Rulebook& rules) {
    struct Visit {
        std::string name;
        Trace users;
        std::size_t next = 0;
    };

    std::set<std::string> complete;
    for (const auto& name : rules.order) {
        if (!rules.performs(name, strata::Effect::membership) || complete.count(name)) continue;

        std::set<std::string> active{name};
        std::vector<Visit> path{{name, rules.dependents(name)}};
        while (!path.empty()) {
            auto& current = path.back();
            if (current.next == current.users.size()) {
                complete.insert(current.name);
                active.erase(current.name);
                path.pop_back();
                continue;
            }

            const auto& use = current.users[current.next++];
            const auto target = use.owner;
            if (complete.count(target)) continue;
            if (!active.insert(target).second) {
                rules.symbols.block(target, "cyclic membership ^" + current.name, use.at, use.site, "Contradiction");
                continue;
            }
            path.push_back({target, rules.dependents(target)});
        }
    }
}

void linkSelectors(Rulebook& rules) {
    Sources sources{rules, {}, {}};
    for (const auto& name : rules.order) {
        if (rules.symbols.origin(name) != name) continue;
        const auto& item = rules.declarations.at(name);
        if (!rules.roles().count(item.parent)) continue;

        const auto& fields = rules.role(name);
        const auto& parent = required(item, fields.subject);
        const auto base = sources.subject(parent);
        rules.subjectModels.emplace(name, base);
        const bool writes = fields.effect == strata::Effect::update;
        const bool peers = rules.peerGroup(name);
        std::vector<Binding> inputs;
        if (writes) {
            for (const auto& entry : item.bindings) {
                if (!entry.ordered && entry.key != fields.subject && entry.key != fields.expression) inputs.push_back(entry);
            }
        }

        std::size_t branch = 0;
        for (const auto& body : item.bindings) {
            if ((body.ordered && !body.expressionRows) || &body == &parent || !body.arrow.empty()) continue;
            if (peers ? body.value == "else" : body.key != fields.expression) continue;

            auto clause = bindExpression(rules.symbols, name, parent, base, body,
                                         writes ? "" : "Boolean", inputs, writes);
            if (writes) bindMutations(rules, clause);

            for (std::size_t i = 1 + inputs.size(); i < clause.parameters.size(); ++i) {
                const auto& input = clause.nodes[clause.parameters[i].slot];
                // Whole-binding references already have an entry in the symbol index.
                if (input.text != body.value) rules.symbols.reference(name, input.site, input.text, input.at);
                sources.resolve(input.text.substr(1), input.at);
            }

            auto output = name;
            if (peers) output = body.key;
            else if (!writes) output = rules.branches.at(name).outputs.at(branch++);
            rules.clauses.emplace(output, std::move(clause));
        }
    }

    for (const auto& [name, group] : rules.branches) {
        const auto& item = rules.declarations.at(name);
        if (!group.peers() || item.anonymous()) continue;

        rules.catalog.declareProperty(name, rules.subjectModels.at(name), item.parent);
    }

    for (const auto& [name, body] : rules.clauses) {
        for (const auto& mutation : body.mutations) {
            const auto& field = body.nodes[mutation.destination];
            const auto contract = rules.catalog.read(rules.subjectModels.at(name), field.text);
            if (contract.derived || contract.provided) {
                rules.symbols.block(name, field.text + " is read-only", field.at, field.site, "InvalidAddress");
            }
        }
    }

    linkRelationshipRequirements(rules);
    linkLiveParameters(rules);
    linkExpressions(rules.clauses, rules.functions, rules.catalog, rules.symbols);
    checkTests(rules);
    rules.symbols.resolve();

    // A derived selector and its underlying model share the same evidence.
    for (const auto& [name, base] : rules.subjectModels) {
        for (const auto& parent : rules.selectors(name)) {
            if (base == parent) continue;
            for (const auto& use : rules.symbols.find(base)->expected) {
                if (use.owner == name) rules.symbols.expect(parent, use);
            }
        }
    }
}

} // namespace strix::compiler
