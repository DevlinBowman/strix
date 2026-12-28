// Give every world the same native contracts. The selected universe adds
// its own policies before the world links selectors, functions and actions.
#include "compiler/compile.hpp"
#include "compiler/declarations/collect.hpp"
#include "compiler/rules/link.hpp"
#include "discovery/rules/partitions.hpp"
#include "language/native.hpp"
#include "language/universe/universe.hpp"

#include <utility>

namespace strix {

Program compile(Document source, UniverseSource universe, std::map<std::string, Annotations> bindingNotes) try {
    auto rules = std::make_shared<Rulebook>();
    static const auto defaults = std::make_shared<const strata::Universe>();
    rules->universe = universe ? std::move(universe) : defaults;
    for (const auto& item : source) {
        if (item.instance || item.openingBindings || item.contribution) continue;
        rules->order.push_back(subject(item));
    }

    NativeNames roles;
    for (const auto& [name, role] : rules->roles()) {
        roles.emplace(name, role.at.file == native::path ? "Strix" : "Strata");
    }

    auto module = collect(std::move(source), roles, ExternalBindings::expressions);
    rules->bindingNotes = std::move(bindingNotes);
    for (const auto& binding : module.subjects) {
        if (!binding.annotations.empty()) rules->bindingNotes.emplace(binding.key, binding.annotations);
    }

    compiler::indexBranches(*rules, module);
    rules->catalog = Catalog::link(module);
    if (const auto* policy = rules->universe->collectionPolicy()) policy->provideRelationships(rules->catalog);

    rules->declarations = std::move(module.definitions);
    rules->symbols = std::move(module.symbols);

    for (const auto& [role, origin] : roles) rules->symbols.supply(role, rules->universe->module().symbols);

    rules->functions = std::move(module.functions);
    compiler::linkSelectors(*rules);
    discovery::discoverPartitions(*rules);

    return {rules, std::move(module.opening), std::move(module.subjects), std::move(module.output)};
} catch (Failure& failure) {
    auto& finding = failure.diagnostic;
    if (finding.type == "InvalidDeclaration") finding.phase = Phase::discovery;
    throw;
}

} // namespace strix
