// Validate all applicable subjects against one projection, including observers reached through other objects.
// Retain the reads of the failed predicate while the original records are still available.
#include "runtime/world.hpp"
#include "language/universe/universe.hpp"

#include <set>

namespace strix {
namespace {

using Steps = std::vector<strata::Requirement>;

void observations(Diagnostic& finding, const std::vector<FieldRead>& reads, const Evaluation* live,
                  std::set<std::string>& seen) {
    for (const auto& read : reads) {
        const auto* id = std::get_if<InstanceId>(&read.subject);
        const auto* ref = std::get_if<Reference>(&read.subject);
        if (!id && !ref) continue;

        auto path = read.field;
        if (!id || id->name != finding.subject) path = "@" + (id ? id->name : ref->name) + "." + path;
        if (!seen.insert(path).second) continue;

        ObservationValue fact{path, read.value};
        if (live && id) {
            const auto& current = live->lookup(*id);
            const auto* value = current.find(read.field);
            const auto* scalar = value ? std::get_if<Scalar>(value) : nullptr;
            if (scalar) fact.value = *scalar;
            else if (live->relationship) {
                if (const auto other = live->relationship(*id, read.field)) fact.value = *other;
            }
            if (!(fact.value == read.value)) fact.proposed = read.value;
        }
        finding.facts.push_back(std::move(fact));
    }
}

void observations(Diagnostic& finding, const Steps& steps, const Evaluation* live,
                  std::set<std::string>& seen) {
    for (const auto& step : steps) {
        observations(finding, step.reads, live, seen);
        for (const auto& tests : step.tests) observations(finding, tests, live, seen);
        for (const auto& source : step.sources) observations(finding, source, live, seen);
    }
}

Diagnostic refusal(const Eligibility& decision) {
    const auto& rules = *decision.rules;
    const auto& request = decision.steps.back().name;
    auto owner = decision.rejectedBy;
    if (!rules.hasClause(owner)) owner = request;

    const bool action = rules.performs(request, strata::Effect::update);
    const auto& item = rules.declaration(owner);
    const auto& root = rules.symbols.origin(owner);
    Diagnostic finding{"UnsatisfiedRequirement", Phase::runtime, {Layer::world, {}, item.at}, decision.reason()};
    if (action && decision.rejectedBy == request && !rules.role(request).guard.empty()) {
        const auto& key = rules.role(request).guard;
        const auto& module = rules.universe->module();
        finding.origin.at = required(module.definitions.at(item.parent), key).at;
        module.symbols.explain(finding, item.parent, key);
    } else {
        std::string key;
        if (rules.peerGroup(root)) key = owner;
        else if (rules.hasClause(owner)) {
            const auto& role = rules.role(owner);
            key = rules.performs(owner, strata::Effect::update) ? role.subject : role.expression;
        }
        for (const auto& binding : item.bindings) {
            if (binding.key == key) finding.origin.at = binding.at;
        }
        rules.symbols.explain(finding, root, key);
    }
    finding.subject = decision.subject.name;
    if (action) finding.change = request + "." + rules.role(request).expression;

    std::set<std::string> seen;
    observations(finding, decision.steps, nullptr, seen);
    return finding;
}

} // namespace

// A host may require a particular result of an authored function. Explain the
// decision from this evaluation, even if the caller later changes the World.
Failure CallTrace::refusal(const Rulebook& rules, const std::string& detail) const {
    const auto& body = rules.functions.at(function);
    Diagnostic finding{"UnsatisfiedRequirement", Phase::runtime, {Layer::world, function, body.at}, detail};
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const auto& input = body.nodes[body.parameters.at(i).slot];
        finding.facts.push_back({input.text, arguments[i]});
    }
    finding.facts.push_back({function, result.value});

    std::set<std::string> seen;
    observations(finding, result.reads, nullptr, seen);
    for (const auto& check : result.decisions) observations(finding, check.steps, nullptr, seen);
    return Failure(std::move(finding));
}

Refusal::Refusal(Eligibility result)
    : Failure(refusal(result)), decision(std::move(result)) {}

void World::validate(const Evaluation& projected, const std::string& change) const {
    if (book->invariants.empty()) return;
    const auto live = evaluation();
    for (const auto& name : book->invariants) {
        const auto* symbol = book->symbols.find(name);
        if (!symbol->ready()) {
            // An open selector imposes no demand on unrelated subjects. Once applicable,
            // an unresolved guarantee cannot be used as evidence of a valid state.
            for (const auto& parent : book->selectors(name)) {
                if (!book->symbols.find(parent)->ready()) continue;
                const auto source = book->selection(parent);
                for (const auto& [id, object] : objects) {
                    if (book->rejectedBy(source, id, projected).empty()) book->symbols.require(name);
                }
            }
            continue;
        }

        const auto path = book->selection(name);
        for (const auto& [id, object] : objects) {
            if (!book->catalog.is(object.definition, path.model)) continue;
            Steps steps;
            if (book->rejectedBy(path, id, projected, &steps) != name) continue;

            const auto& clause = book->role(name).expression;
            const auto& at = required(book->declaration(name), clause).at;
            Diagnostic finding{"InvariantViolation", Phase::runtime, {Layer::world, {}, at}};
            book->symbols.explain(finding, name, clause);
            finding.subject = id.name;
            finding.change = change;
            std::set<std::string> seen;
            observations(finding, steps, change.empty() ? nullptr : &live, seen);
            throw Failure(std::move(finding), name + " violated by " + id.name);
        }
    }
}

} // namespace strix
