// Strata guarantees that each refinement tests the same subject. Combine
// the language's bounds only along that path and never assume a field cap.
#include "discovery/rules/consequences.hpp"
#include "language/rules/rules.hpp"

#include <algorithm>
#include <utility>

namespace strix {

static std::vector<std::string> descendants(const Rulebook& rules, const std::string& root) {
    std::vector<std::string> models{root};
    for (std::size_t i = 0; i < models.size(); ++i) {
        const auto& entry = *rules.symbols.find(models[i]);
        for (const auto& use : entry.users) {
            if (!use.site.empty() || use.token.front() != '^') continue;
            if (rules.catalog.instantiable(use.owner)) models.push_back(use.owner);
        }
    }
    return models;
}

strata::Consequences Rulebook::consequences(const strata::Selection& path,
                                           const expression::Mutation& mutation) const {
    if (path.action.empty()) throw runtimeFailure("InvalidOperand", "expected an action");

    strata::Consequences result;
    const auto& body = clauses.at(path.action);
    const auto& field = body.nodes[mutation.destination].text;
    std::vector<expression::Bounds> exact;
    for (std::size_t i = 0; i < path.filters.size(); ++i) {
        const auto& name = path.filters[i];

        // Neither a later branch nor a custom policy guarantees the first
        // condition. Leave its bounds open until we can prove them.
        const auto& group = branches.at(symbols.origin(name));
        if (group.peers()) {
            if (group.coverage != strata::Branches::Coverage::complete || !clauses.count(name)) continue;
        } else if (symbols.origin(name) != name) {
            continue;
        }
        if (!role(name).result.empty()) continue;

        const auto& test = clauses.at(name);
        const auto input = test.parameters.front().slot;
        const bool complete = expression::constrain(result.before, test, input, field);
        if (result.before.empty()) return result;

        // Re-establishing a child also requires re-establishing every parent.
        if (complete && exact.size() == i) exact.push_back(result.before);
    }

    if (role(path.action).result.empty()) {
        const auto& value = body.nodes[mutation.result];
        if (value.kind == expression::Kind::literal || result.before.boundedOnBothSides()) {
            result.after = expression::translated(result.before, body, body.parameters.front().slot, field, mutation.result);
        }
    }

    // A proof about one field cannot certify a transition that also changes others.
    if (result.after && body.mutations.size() == 1) {
        for (std::size_t i = 0; i < exact.size(); ++i) {
            if (!exact[i].contains(*result.after)) break;
            result.preserved.push_back(path.filters[i]);
        }
    }

    const auto models = descendants(*this, path.model);
    std::vector<std::string> related;
    for (const auto& [name, entry] : symbols.all()) {
        if (entry.instanceOf.empty() || !catalog.is(entry.instanceOf, path.model)) continue;
        const auto users = observers({name.substr(2)}, field);
        related.insert(related.end(), users.begin(), users.end());
    }

    followField(models, field, [&](strata::Impact impact) {
        // Preserving one outcome also keeps its siblings out of the result.
        for (const auto& kept : result.preserved) {
            if (symbols.origin(kept) == symbols.origin(impact.selector)) return false;
        }

        result.possible.push_back(std::move(impact));
        return true;
    }, related);
    return result;
}

} // namespace strix
