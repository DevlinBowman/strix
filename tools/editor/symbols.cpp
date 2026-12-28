// Describe the names available to an author using linked schemas, inferred
// parameters and the exact declarations used for navigation.
#include "index.hpp"
#include "standard/library.hpp"
#include "language/universe/universe.hpp"

namespace strix::editor {

void Index::builtins(bool supplied) {
    for (const auto& [name, type] : primitives()) {
        const Span target{type.at};
        names.emplace(name, target);
        if (!supplied) describeSymbol(target, "primitive", name, {}, type.description);
    }

    for (const auto& [key, declaration] : library::declarations()) {
        const Span target{declaration.at};
        names.emplace(key, target);
        if (!supplied) describeSymbol(target, "library", "Strix" + key.substr(1), {}, declaration.description);
    }

    if (!supplied) return;
    for (const auto& [name, type] : strata::clauseTypes()) {
        const Span target{type.at};
        names.emplace(name, target);
        describeSymbol(target, "contract", name, {}, type.description);
    }
}

static void locals(const Sources& source, const expression::Function& body) {
    using expression::Kind;
    for (const auto& node : body.nodes) {
        if (node.kind != Kind::input && node.kind != Kind::local) continue;
        if (!identifier(node.text) || node.at.valueColumn) continue;

        const auto site = source.key(node.at, node.text);
        describeSymbol(site, "local", node.text, body.name, node.type);
    }
}

void Index::describe(const Document& items, const strata::Universe* supplied) const {
    for (const auto& item : items) {
        if (item.openingBindings) continue;
        if (item.name == "_") continue;

        const auto& site = names.at(subject(item));
        if (item.instance) {
            describeSymbol(site, "instance", item.name, {}, item.parent);
            continue;
        }

        if (!item.result.empty()) {
            const auto& functions = supplied ? supplied->module().functions : rules->functions;
            const auto& body = functions.at(item.name);
            describeSymbol(site, "function", item.name, {}, body.output);
            locals(source, body);
            continue;
        }

        if (supplied && supplied->roles().count(item.name)) {
            describeSymbol(site, "role", item.name);
            for (const auto& [key, field] : supplied->role(item.name).schema) {
                describeSymbol(source.key(field.at, key), "clause", key, item.name, field.type);
            }
            continue;
        }

        if (rules && rules->subjectModels.count(item.name)) {
            describeSymbol(site, "rule", item.name, item.parent, rules->subjectModels.at(item.name));
            continue;
        }

        describeSymbol(site, "definition", item.name, {}, item.parent);
        if (!rules || !rules->catalog.instantiable(item.name)) continue;

        const auto& schema = rules->catalog.definition(item.name).schema;
        for (const auto& [key, field] : schema) {
            describeSymbol(source.key(field.at, key), "field", key, item.name, field.type);
        }
    }

    if (!rules) return;
    for (const auto& [name, body] : rules->clauses) locals(source, body);
    for (const auto& [name, entry] : rules->symbols.all()) {
        if (entry.declaredBy.empty()) continue;
        describeSymbol(names.at(name), "state", name, {}, rules->subjectModels.at(entry.declaredBy));
    }
}

} // namespace strix::editor
