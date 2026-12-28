// Compile definition fields in ancestry order and validate their initial values.
#include "language/values.hpp"

#include <set>
#include <utility>

namespace strix {

static void validateKey(const Binding& binding, std::set<std::string>& seen) {
    if (!identifier(binding.key)) binding.at.fail("invalid field " + binding.key);
    if (!seen.insert(binding.key).second) binding.at.fail("duplicate field " + binding.key);
}

static void assignField(const Catalog& catalog, const Definition& shape, Fields& values, const Binding& binding) {
    const auto field = shape.schema.find(binding.key);
    if (field == shape.schema.end()) binding.at.fail("unknown field " + binding.key);

    if (field->second.live) binding.at.fail("expected a live binding on an instance for " + binding.key);

    values.insert_or_assign(binding.key, fieldValue(catalog, field->second, binding));
}

static void complete(const Catalog& catalog, const Declaration& item, Definition& model) {
    if (!item.parent.empty()) {
        const auto& base = catalog.definition(item.parent);
        model.schema = base.schema;
        model.values = base.values;
    }

    std::set<std::string> seen;
    for (const auto& binding : item.bindings) {
        validateKey(binding, seen);

        if (!model.schema.count(binding.key) && (binding.ordered || !binding.original.empty()) &&
            binding.value.find('^') != 0) {
            const auto type = binding.ordered ? std::string{} : literalType(binding.value);
            if (!binding.ordered && type.empty()) binding.at.fail("expected a captured scalar");

            model.schema.emplace(binding.key, Field{binding.at, type, {}, false, false, binding.ordered});
            assignField(catalog, model, model.values, binding);
            continue;
        }

        // An inline record supplies its declared type and a default.
        // An ordinary reference on a root supplies its own nominal type.
        if ((item.parent.empty() || binding.inlineRecord) && binding.value.find('@') == 0 &&
            !model.schema.count(binding.key)) {
            const auto name = binding.value.substr(1);
            const auto& type = binding.inlineRecord ? catalog.definition(name).parent : name;
            model.schema.emplace(binding.key, Field{binding.at, type, {}});
            assignField(catalog, model, model.values, binding);
            continue;
        }

        const bool typed = binding.value.find('^') == 0 ||
                           (!binding.entries.empty() && binding.entries.front().key.find('^') == 0);
        if (item.parent.empty() || typed) {
            const auto field = fieldType(catalog, binding);
            const auto added = model.schema.emplace(binding.key, field);
            if (!added.second) binding.at.fail("cannot redefine field " + binding.key);
        } else {
            assignField(catalog, model, model.values, binding);
        }
    }
}

Catalog Catalog::compile(const Declarations& declarations, const ExternalTypes& roles) {
    Catalog catalog;
    catalog.external = roles;

    std::map<std::string, const Declaration*> pending;
    for (const auto& [name, item] : declarations) {
        if (!item.result.empty()) {
            catalog.external.emplace(name, name);
            continue;
        }
        if (item.instance || name != item.name) item.at.fail("expected definition " + name);
        catalog.records.emplace(name, Definition{item.at, item.parent, {}, {}, item.rowKey});
        pending.emplace(name, &item);
    }

    // Check the entire ancestry graph before resolving any reference through it.
    std::vector<const Declaration*> order;
    while (!pending.empty()) {
        auto current = pending.begin();
        std::vector<const Declaration*> chain;
        std::set<std::string> path;

        while (current != pending.end()) {
            const auto& item = *current->second;
            if (!path.insert(item.name).second) item.at.fail("cyclic parent of " + item.name, "CyclicAncestry", Phase::discovery);
            if (!item.parent.empty() && !catalog.records.count(item.parent)) {
                item.at.fail("unknown parent ^" + item.parent);
            }

            chain.push_back(&item);
            current = pending.find(item.parent);
        }

        for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
            order.push_back(*it);
            pending.erase((*it)->name);
        }
    }

    for (const auto* item : order) complete(catalog, *item, catalog.records.at(item->name));
    return catalog;
}

} // namespace strix
