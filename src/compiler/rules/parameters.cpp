// Refine live parameter types before linking the reads allowed by their memberships.
#include "compiler/expressions/functions.hpp"
#include "compiler/rules/link.hpp"

namespace strix::compiler {

static void refinePaths(const Rulebook& rules, expression::Function& body,
                        expression::Slot root, const std::string& membership) {
    const auto types = rules.relationshipTypes(membership);
    if (types.empty()) return;

    for (auto& node : body.nodes) {
        if (node.kind != expression::Kind::field || node.inputs.front() != root) continue;
        const auto field = types.find(node.text);
        if (field == types.end() || !node.type.empty()) continue;

        const auto base = rules.catalog.read(body.nodes[root].type, node.text);
        if (base.evidence != Evidence::pending && !rules.catalog.is(field->second, base.type)) continue;

        node.type = field->second;
        node.refined = true;
    }
}

void linkLiveParameters(Rulebook& rules) {
    const auto link = [&](const std::string& name, expression::Function& function) {
        for (auto& parameter : function.parameters) {
            if (!parameter.live) continue;

            auto& input = function.nodes[parameter.slot];
            if (input.type.empty() || rules.catalog.instantiable(input.type)) continue;
            const auto* entry = rules.symbols.find(input.type);
            if (!entry || !entry->defined()) continue;

            if (!rules.performs(input.type, strata::Effect::membership) || rules.peerGroup(input.type)) {
                rules.symbols.block(name, "expected a live type or membership, got ^" + input.type,
                                         input.at, input.site, "IncompatibleType");
                continue;
            }

            parameter.membership = input.type;
            input.type = rules.subjectModels.at(rules.symbols.origin(parameter.membership));
            refinePaths(rules, function, parameter.slot, parameter.membership);
        }
    };

    for (auto& [name, function] : rules.functions) link(name, function);
    for (auto& [name, body] : rules.clauses) {
        if (rules.performs(name, strata::Effect::update)) link(name, body);
        const auto& parents = rules.selectors(name);
        if (parents.size() == 1) refinePaths(rules, body, *body.subject, parents.front());
    }
    linkFunctions(rules.functions, rules.catalog, rules.symbols);
}

} // namespace strix::compiler
