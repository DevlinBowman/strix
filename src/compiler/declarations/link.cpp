// A role can name another identity before that identity is complete. Keep
// its references readable in the same catalog as ordinary definition fields.
#include "language/values.hpp"

namespace strix {

Catalog Catalog::linkData(const Module& module) {
    const auto& roles = module.symbols.external();
    Declarations data;
    for (const auto& [name, item] : module.definitions) {
        if (roles.count(name)) continue;

        const auto* entry = module.symbols.find(name);
        if (!entry) item.at.fail("unindexed definition " + name);
        if (entry->ready() || !item.result.empty()) data.emplace(name, item);
    }

    auto catalog = compile(data, roles);
    for (const auto& item : module.opening) {
        if (item.identity() != "_") catalog.individuals.emplace(item.identity(), item.parent);
        for (const auto& field : item.bindings) {
            if (!field.arrow.empty()) catalog.observeRelationship(item.parent, field.key);
        }
    }
    return catalog;
}

Catalog Catalog::link(const Module& module) {
    auto catalog = linkData(module);
    for (const auto& [name, role] : module.symbols.external()) {
        if (role.empty()) continue;

        const auto& item = module.definitions.at(module.symbols.origin(name));
        Definition record{item.at, role, {}, {}};
        for (const auto& field : item.bindings) {
            if (field.expressionRows) continue;
            if (field.ordered) {
                if (!module.symbols.find(name)->ready()) continue;
                record.schema.emplace(field.key, Field{field.at, {}, {}, false, false, true});
                record.values.emplace(field.key, orderedValues(catalog, field));
                continue;
            }
            if (field.value.find_first_of("^@") != 0) continue;
            if (module.bindings == ExternalBindings::expressions && field.value.front() == '@') continue;
            const auto target = field.value.substr(1);
            if (!symbol(target)) continue;

            record.schema.emplace(field.key, Field{field.at, {}, {}});
            record.values.emplace(field.key, Reference{target});
        }

        catalog.records.emplace(name, std::move(record));
    }
    return catalog;
}

} // namespace strix
