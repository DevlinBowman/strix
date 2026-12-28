// Prove exactly one state over an integer field when the linked predicates
// describe exact intervals. Everything else stays subject to a live check.
#include "discovery/expressions/bounds.hpp"
#include "discovery/rules/partitions.hpp"

#include <set>
#include <sstream>

namespace strix::discovery {
namespace {

using Coverage = strata::Branches::Coverage;
using Bounds = expression::Bounds;

struct Boundary {
    std::vector<std::string> enter;
    std::vector<std::string> leave;
};

struct Partition {
    std::string field;
    std::map<std::int64_t, Boundary> edges;

    bool interval(const expression::Function& body, Bounds& bounds) {
        const auto input = body.parameters.front().slot;
        const auto& result = body.nodes.at(body.result);
        if (result.kind == expression::Kind::literal && result.type == "Boolean") {
            if (result.text == "false") bounds = {1, 0};
            return true;
        }

        if (field.empty()) {
            for (const auto& node : body.nodes) {
                if (node.kind != expression::Kind::field || node.inputs.front() != input) continue;
                if (node.type != "Integer") return false;
                field = node.text;
                break;
            }
        }
        return !field.empty() && expression::constrain(bounds, body, input, field);
    }

    bool collect(const Rulebook& rules, const strata::Branches& group, const Bounds& domain) {
        edges[domain.lower];
        for (const auto& name : group.outputs) {
            if (name == group.fallback) continue;
            Bounds bounds = domain;
            if (!interval(rules.clauses.at(name), bounds)) return false;
            if (bounds.empty()) continue;

            edges[bounds.lower].enter.push_back(name);
            edges[bounds.upper + 1].leave.push_back(name);
        }
        return true;
    }

    std::string conflicts(const Bounds& domain, bool fallback) const {
        std::set<std::string> active;
        std::ostringstream message;
        bool gap = false;
        bool overlap = false;
        for (const auto& [value, edge] : edges) {
            if (value > domain.upper) break;
            for (const auto& name : edge.leave) active.erase(name);
            active.insert(edge.enter.begin(), edge.enter.end());

            if (active.size() == 1) continue;
            if (active.empty() ? (gap || fallback) : overlap) continue;
            if (gap || overlap) message << ", ";
            if (active.empty()) {
                gap = true;
                message << "gap";
            } else {
                overlap = true;
                message << "overlap";
                for (const auto& name : active) message << " ^" << name;
            }
            if (!field.empty()) message << " at " << field << " : " << value;
        }
        return message.str();
    }
};

} // namespace

void discoverPartitions(Rulebook& rules) {
    // The same exact interval analysis can expose an impossible guarantee before realization.
    for (const auto& name : rules.invariants) {
        if (!rules.symbols.find(name)->ready() || !rules.role(name).result.empty()) continue;
        const auto& body = rules.clauses.at(name);
        Bounds bounds;
        Partition predicate;
        if (predicate.interval(body, bounds) && bounds.empty()) {
            rules.symbols.block(name, "no subject can satisfy " + name, body.at,
                                rules.role(name).expression, "Contradiction");
        }
    }

    for (auto& [owner, group] : rules.branches) {
        if (!group.peers() || !rules.symbols.find(owner)->ready() || !rules.role(owner).result.empty()) continue;

        // A subset of players may exclude the apparent gap. Only claim a
        // witness if the domain of the source is itself known exactly.
        const auto& parents = rules.selectors(owner);
        if (parents.size() != 1 || !rules.catalog.instantiable(parents.front())) continue;

        Partition partition;
        const expression::Bounds domain;
        if (!partition.collect(rules, group, domain)) continue;

        const auto issue = partition.conflicts(domain, !group.fallback.empty());
        group.coverage = issue.empty() ? Coverage::complete : Coverage::invalid;
        if (!issue.empty()) rules.symbols.block(owner, issue, rules.declaration(owner).at, {}, "Contradiction");
    }
    rules.symbols.resolve();
}

} // namespace strix::discovery
