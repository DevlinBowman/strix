// Select wording from the linked Universe contract. Only that contract can supply clause templates.
#include "inspection/description/reading.hpp"
#include "language/universe/universe.hpp"

namespace strix::inspection::reading {
namespace {

std::string mutation(const Function& body, const expression::Mutation& row) {
    const auto destination = row.destination;
    const auto& field = body.nodes.at(destination).text;
    const auto& result = body.nodes.at(row.result);

    // Only a relative change shares its left operand with the write destination.
    if (!row.assignment) {
        const auto operation = result.text == "+" ? "Increase" : "Decrease";
        return say(operation, {field, phrase(body, result.inputs.back())});
    }
    return say("Assignment", {field, phrase(body, row.result)});
}

std::string header(const Rulebook& rules, const Declaration& item, const Declaration& type) {
    if (!item.question.empty()) {
        auto condition = say("Membership", {item.bindings.front().value.substr(1)});
        if (item.question.find_first_of(" \t") != std::string::npos) {
            const auto& body = rules.clauses.at(item.name);
            condition = binary("and", {condition, say("Group", {phrase(body, body.result)})});
        }
        return say("NamedFilter", {item.name, condition});
    }

    if (item.anonymous()) return say("AnonymousDecision", {item.parent});
    if (rules.peerGroup(item.name)) return say("Decision", {item.name, item.parent});

    return contract(type.annotations, item.name, say("Rule", {item.name, item.parent}));
}

} // namespace

void Writer::rule(const Declaration& item, const strata::Role& role) {
    const auto& type = rules.universe->module().definitions.at(item.parent);
    line(0, header(rules, item, type));
    notes(1, item.annotations);

    const auto name = subject(item);
    const bool peers = rules.peerGroup(name);
    const bool update = role.effect == strata::Effect::update;
    auto output = name;
    for (std::size_t i = 0; i < item.bindings.size(); ++i) {
        const auto& entry = item.bindings[i];
        const auto& key = entry.key;
        if (only && only != &entry) {
            if (key == "else") output = entry.value;
            continue;
        }
        if (i < item.headerBindings()) {
            notes(2, entry.annotations);
            continue;
        }
        if ((entry.ordered && !entry.expressionRows) || !entry.arrow.empty()) {
            data(entry, false);
            continue;
        }

        if (key == role.subject) {
            const auto members = join(entry.references, " or ");
            const auto& notes = required(type, key).annotations;
            line(1, contract(notes, members, say("RuleSubject", {key, members})));
        } else if (peers) {
            if (entry.value == "else") {
                line(1, say("Fallback", {key}));
            } else {
                const auto& body = rules.clauses.at(key);
                line(1, say("Outcome", {key, phrase(body, body.result)}));
            }
        } else if (key == role.expression) {
            const auto& body = rules.clauses.at(output);
            const auto& notes = required(type, key).annotations;
            if (update) {
                if (!body.steps.empty()) line(1, say("OrderedChange"));
                for (const auto& step : body.steps) {
                    auto reading = "RequiredStep";
                    if (step.acceptance == expression::Step::attempt) reading = "OptionalStep";
                    if (step.acceptance == expression::Step::first) reading = "FirstStep";
                    line(2, say(reading, {phrase(body, step.result)}));
                }
                for (std::size_t row = 0; row < body.mutations.size(); ++row) {
                    const auto& source = entry.entries.empty() ? entry : entry.entries.at(row);
                    const auto value = source.original.empty() ? mutation(body, body.mutations[row]) : source.original;
                    line(1, contract(notes, value, say("RuleMutation", {key, value})));
                }
            } else {
                const auto value = entry.original.empty() ? phrase(body, body.result) : entry.original;
                line(1, contract(notes, value, say("RulePredicate", {value, key})));
            }
        } else if (key == "else") {
            output = entry.value;
            line(1, say("Alternative", {output}));
        } else {
            line(1, parameter(entry, rules));
        }
        notes(2, entry.annotations);
    }
}

} // namespace strix::inspection::reading
