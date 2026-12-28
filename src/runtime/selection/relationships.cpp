// Validate required live links in the same evaluation that established membership.
#include "runtime/selection/selection.hpp"

namespace strix {

void strata::SelectionRun::checkRelationships(const std::string& name, Requirement* step) const {
    for (const auto& field : rules.declaration(name).bindings) {
        if (field.arrow.empty()) continue;

        const auto value = evaluation.member(id, field.key);
        const auto route = id.name + "." + field.key;
        const auto reject = [&](const std::string& detail) {
            Diagnostic finding{"UnsatisfiedRequirement", Phase::runtime, {Layer::world, {}, field.at}, detail};
            rules.symbols.explain(finding, name, field.key);
            finding.subject = id.name;
            throw Failure(std::move(finding), field.at.location() + ": " + detail);
        };
        if (!value) reject(name + " requires " + route + " -> " + field.value);

        const auto check = [&](const Scalar& target) {
            const auto* live = std::get_if<InstanceId>(&target);
            if (!live || !rules.catalog.is(evaluation.lookup(*live).definition, field.value.substr(1))) {
                reject(route + " requires " + field.value + " for " + name);
            }
            if (step) step->reads.push_back({id, field.key, target, field.at});
        };

        if (const auto* scalar = std::get_if<Scalar>(&*value)) {
            check(*scalar);
        } else if (const auto* ids = std::get_if<InstanceList>(&*value)) {
            for (const auto& target : *ids) check(target);
        } else {
            reject("expected live destinations at " + route);
        }
    }
}

} // namespace strix
