// Discover roles from their two declared clause types. A universe can
// optionally attach a further condition or a rule for adjusting the proposal.
#include "compiler/declarations/collect.hpp"
#include "compiler/expressions/functions.hpp"
#include "interpreter/evaluation.hpp"
#include "language/universe/universe.hpp"
#include "compiler/universe/policies.hpp"
#include "language/native.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace strix::strata {

namespace {

const Document& contracts() {
    static const auto defaults = [] {
        std::istringstream input(native::source);
        return read(input, native::path);
    }();

    return defaults;
}

Document withDefaults(Document source) {
    for (const auto& contract : contracts()) {
        const auto supplied = [&](const Declaration& item) {
            return !item.instance && item.name == contract.name;
        };
        if (std::none_of(source.begin(), source.end(), supplied)) source.push_back(contract);
    }
    return source;
}

NativeNames clauses() {
    NativeNames result;
    for (const auto& [name, type] : clauseTypes()) result.emplace(name, "Strata");
    return result;
}

void bindUnique(std::string& slot, const std::string& key, const Source& at) {
    if (!slot.empty()) at.fail("ambiguous bindings " + slot + " and " + key);
    slot = key;
}

Role fields(const Definition& shape, const std::string& name) {
    Role role{Effect::membership, {}, {}};
    role.at = shape.at;

    for (const auto& [key, field] : shape.schema) {
        if (shape.values.count(key)) continue;
        if (field.ordered || !field.keyType.empty()) field.at.fail("expected a scalar clause on " + name);

        if (field.type == "Selector") {
            bindUnique(role.subject, key, field.at);
        } else if (field.type == "Predicate" || field.type == "Mutation") {
            bindUnique(role.expression, key, field.at);
            if (field.type == "Mutation") role.effect = Effect::update;
        } else {
            field.at.fail("unexpected clause " + name + "." + key);
        }
    }

    if (role.subject.empty()) shape.at.fail(name + " needs a ^Selector");
    if (role.expression.empty()) shape.at.fail(name + " needs a ^Predicate or ^Mutation");
    if (name == "Invariant") {
        if (role.effect == Effect::update) shape.at.fail("Invariant requires a predicate");
        role.effect = Effect::guarantee;
    }
    return role;
}

Role link(const Module& code, const Catalog& catalog, const std::string& name) {
    code.symbols.require(name);
    const auto& shape = catalog.definition(name);
    auto role = fields(shape, name);

    const bool writes = role.effect == Effect::update;
    const Evaluation universe{code.functions, catalog, code.symbols};
    for (const auto& [key, value] : shape.values) {
        const auto& at = shape.schema.at(key).at;
        const auto& target = get<Reference>(shape.values, key).name;
        if (!code.functions.count(target)) at.fail("expected a function, got @" + target);

        const auto kind = policyRole(universe, writes, target);
        if (kind.text == "Guard") {
            bindUnique(role.guard, key, at);
        } else if (kind.text == "Result") {
            bindUnique(role.result, key, at);
        } else {
            const auto expected = writes ? "one Boolean returning Boolean or two Integers returning Integer"
                                         : "two Booleans returning Boolean";
            at.fail(name + "." + key + " -> @" + target + " expected " + expected);
        }
    }

    return role;
}

} // namespace

Universe::Universe(Document source) try
    : code(collect(withDefaults(std::move(source)), clauses(), ExternalBindings::data, Layer::universe)),
      catalog(Catalog::link(code)) {
    if (!code.subjects.empty()) code.subjects.front().at.fail("subject bindings belong in the world");
    if (!code.output.empty()) code.output.front().at.fail(code.output.front().key + " belongs in the world");
    if (!code.opening.empty()) code.opening.front().at.fail("live instances belong in the world");
    linkFunctions(code.functions, catalog, code.symbols);

    // Follow the same incoming references shown by the inspector. A function
    // parameter can mention a clause without declaring a new role.
    for (const auto& [type, contract] : clauseTypes()) {
        for (const auto& use : code.symbols.find(type)->users) {
            if (use.site.empty() || use.token.front() != '^' || linked.count(use.owner)) continue;
            if (!code.definitions.at(use.owner).result.empty()) continue;

            linked.emplace(use.owner, link(code, catalog, use.owner));
        }
    }

    // A declaration replacing a default must still supply a usable contract.
    for (const auto& contract : contracts()) {
        if (contract.name == CollectionPolicy::type) {
            linkCollections(contract);
            continue;
        }

        if (!linked.count(contract.name)) {
            code.definitions.at(contract.name).at.fail("expected a role for " + contract.name);
        }
    }
} catch (Failure& failure) {
    auto& finding = failure.diagnostic;
    finding.origin.layer = Layer::universe;
    if (finding.classification != "Invalid") finding.layer = Layer::universe;
    if (finding.type == "InvalidDeclaration") finding.phase = Phase::discovery;
    throw;
}

} // namespace strix::strata
