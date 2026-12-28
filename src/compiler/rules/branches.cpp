// Give outcomes their identities before linking consumers. A set of named
// tests is one decision, whether or not the decision itself has a name.
#include "compiler/rules/link.hpp"
#include "frontend/source/members.hpp"

#include <algorithm>
#include <utility>

namespace strix::compiler {

static void peers(Module& module, const Declaration& item, const strata::Role& role,
                  const Binding& parent, strata::Branches& group) {
    group.coverage = strata::Branches::Coverage::unknown;
    for (const auto& field : item.bindings) {
        if (field.ordered || &field == &parent || !field.arrow.empty()) continue;
        if (field.key == role.subject || field.key == role.expression || field.key == "else") {
            field.at.fail("expected a state name, got " + field.key);
        }
        if (field.value == "else") {
            if (!group.fallback.empty()) field.at.fail("duplicate else after " + group.fallback);
            group.fallback = field.key;
        }

        module.symbols.output(item, field, true);
        group.outputs.push_back(field.key);
    }
    if (group.outputs.size() < 2) item.at.fail("expected at least two named states");
}

void indexBranches(Rulebook& rules, Module& module) {
    auto heads = std::move(rules.order);
    rules.order.clear();
    for (const auto& name : heads) {
        rules.order.push_back(name);
        auto& item = module.definitions.at(name);
        const auto found = rules.roles().find(item.parent);
        if (found == rules.roles().end()) {
            if (item.anonymous() && module.symbols.find(item.parent)->defined()) {
                item.at.fail("expected a membership rule for :: _");
            }
            continue;
        }

        const auto& fields = found->second;
        for (auto& entry : item.bindings) {
            if (!entry.ordered) continue;
            entry.expressionRows = fields.effect == strata::Effect::update && entry.key == fields.expression;
            if (entry.expressionRows && (!entry.value.empty() || entry.entries.empty())) {
                entry.at.fail("expected an ordered list of actions in " + entry.key);
            }
            if (!entry.expressionRows && (entry.key == fields.subject || entry.key == fields.expression || entry.key == "else")) {
                entry.at.fail("expected a scalar clause " + entry.key);
            }
            const auto sameKey = [&](const Binding& field) { return field.key == entry.key; };
            if (std::count_if(item.bindings.begin(), item.bindings.end(), sameKey) > 1) {
                entry.at.fail("duplicate binding " + entry.key);
            }
        }
        for (auto& field : item.bindings) {
            if (fields.effect == strata::Effect::update && field.key == fields.expression) {
                if (!field.expressionRows) mutationRows(field);
            } else if (!field.ordered && !field.entries.empty() && field.entries.front().key.empty()) {
                field.at.fail("unexpected expression rows in " + field.key);
            }
        }

        const auto& parent = required(item, fields.subject);
        if (parent.references.empty()) parent.at.fail("expected ^Name");

        if (fields.effect == strata::Effect::guarantee) {
            if (item.anonymous()) item.at.fail("expected a named invariant");
            required(item, fields.expression);
            if (item.bindings.size() != 2) item.at.fail("an invariant requires one selector and one predicate");
            rules.invariants.push_back(name);
        }

        const bool membership = fields.effect == strata::Effect::membership;
        const bool predicate = std::any_of(item.bindings.begin(), item.bindings.end(), [&](const Binding& field) {
            return field.key == fields.expression;
        });
        if (membership && !predicate && item.bindings.size() > 1) {
            auto& group = rules.branches[name];
            peers(module, item, fields, parent, group);
            rules.order.insert(rules.order.end(), group.outputs.begin(), group.outputs.end());
            continue;
        }

        if (item.anonymous()) item.at.fail("expected named states for :: _");
        const auto& clause = required(item, fields.expression);
        if (fields.effect == strata::Effect::update) {
            // Typed action inputs are bound by the same invocation as the subject.
            for (const auto& input : item.bindings) {
                if (input.ordered || &input == &parent || &input == &clause) continue;
                if (input.key == fields.subject || input.key == fields.expression) {
                    input.at.fail("duplicate binding " + input.key);
                }
                if (input.references.size() != 1) input.at.fail("expected a typed input on " + name);
            }
            continue;
        }

        auto& outputs = rules.branches[name].outputs;
        outputs.push_back(name);
        bool tested = false;
        for (const auto& field : item.bindings) {
            if (field.ordered || &field == &parent || !field.arrow.empty()) continue;
            if (field.key == fields.expression && !tested) {
                tested = true;
                continue;
            }
            if (field.key != "else" || !tested || field.key == fields.expression) {
                field.at.fail("unexpected " + field.key + " on " + name);
            }

            module.symbols.output(item, field, false);
            outputs.push_back(field.value);
            rules.order.push_back(field.value);
            tested = false;
        }

        if (outputs.size() > 1 && tested) item.bindings.back().at.fail("missing final else on " + name);
    }
    module.symbols.resolve();
}

} // namespace strix::compiler
