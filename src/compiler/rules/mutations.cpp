// Resolve writable destinations and reject invalid or duplicate mutations during linking.
#include "compiler/rules/link.hpp"

#include <set>

namespace strix::compiler {

// Bind the destination before checking the right-hand expression. Only
// assignment can replace a live identity or Boolean. Arithmetic stays numeric.
static void checkDestination(const Rulebook& rules, expression::Function& body,
                             const expression::Mutation& mutation) {
    auto& left = body.nodes[mutation.destination];
    if (left.kind == expression::Kind::reference || left.kind == expression::Kind::instance) {
        left.at.fail("@" + left.text + " is read-only");
    }
    if (left.addressed) left.at.fail(body.fieldPath(left) + " is read-only");
    if (left.kind != expression::Kind::field || left.inputs.front() != body.parameters.front().slot) {
        left.at.fail("expected field = value, field + amount or field - amount");
    }

    const auto& model = rules.subjectModels.at(body.name);
    const auto& catalog = rules.catalog;
    left.type = "Integer";
    if (mutation.assignment && catalog.instantiable(model)) {
        const auto& schema = catalog.definition(model).schema;
        const auto found = schema.find(left.text);
        if (found != schema.end() && found->second.live) {
            if (found->second.many) left.at.fail("expected a single live binding for " + left.text);
            if (!rules.role(body.name).result.empty()) left.at.fail("an integer policy cannot settle a relationship");
            left.type = found->second.type;
        } else if (catalog.read(model, left.text).type == "Boolean") {
            if (!rules.role(body.name).result.empty()) left.at.fail("an integer policy cannot settle a Boolean field");
            left.type = "Boolean";
        }
    }
}

void bindMutations(Rulebook& rules, expression::Function& body) {
    if (!body.steps.empty() && !rules.role(body.name).result.empty()) {
        body.at.fail("an integer settlement policy requires field mutations");
    }

    std::set<std::string> fields;
    for (const auto& mutation : body.mutations) {
        checkDestination(rules, body, mutation);
        const auto& field = body.nodes[mutation.destination];
        if (!fields.insert(field.text).second) {
            rules.symbols.block(body.name, "duplicate mutation of " + field.text, field.at, field.site, "Contradiction");
        }
    }
}

} // namespace strix::compiler
