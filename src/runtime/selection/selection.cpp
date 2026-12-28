// Derive one subject path for inspection, queries, previews and execution.
// A filter can narrow its source and an action can reject an eligible subject.
#include "runtime/selection/selection.hpp"

#include <algorithm>
#include <set>
#include <utility>

namespace strix {

namespace strata {

bool SelectionRun::matches(const std::string& name, Requirement* step, std::size_t depth) {
    const auto& origin = rules.symbols.origin(name);
    auto entry = decisions.find(origin);
    if (entry == decisions.end()) {
        // A failed evaluation must not leave a partial decision for another rule.
        Requirement decision{origin};
        const auto& group = rules.branches.at(origin);
        std::string overlap;
        for (const auto& output : group.outputs) {
            if (output == group.fallback) continue;
            if (rules.clauses.count(output) && !accepts(output, step ? &decision : nullptr, depth)) continue;

            if (decision.selected.empty()) decision.selected = output;
            else overlap += " ^" + output;
            if (!group.peers()) break;
        }

        if (!overlap.empty() || (group.peers() && decision.selected.empty() && group.fallback.empty())) {
            const auto why = overlap.empty() ? "gap" : "overlap ^" + decision.selected + overlap;
            const auto& at = rules.declaration(name).at;
            const auto detail = why + " for ; " + id.name;
            Diagnostic finding{"Contradiction", Phase::runtime, {Layer::world, {}, at}, detail};
            rules.symbols.explain(finding, origin, {});
            finding.subject = id.name;
            throw Failure(std::move(finding), at.location() + ": " + detail);
        }
        if (decision.selected.empty()) decision.selected = group.fallback;
        entry = decisions.emplace(origin, std::move(decision)).first;
    }

    const auto& decision = entry->second;
    if (step) {
        *step = decision;
        step->name = name;
    }
    if (decision.selected != name) return false;

    checkRelationships(name, step);
    return true;
}

// Several alternatives can ask the very same question. Keep each distinct
// decision once in the trace, even when two of its results were requested.
bool SelectionRun::any(const Selection& path, std::vector<Path>* evidence, std::size_t depth) {
    std::set<std::string> checked;
    for (const auto& name : path.alternatives) {
        const auto& origin = rules.symbols.origin(name);
        if (!checked.insert(origin).second) continue;
        if (depth >= 64 || !remaining) throw runtimeFailure("EvaluationLimit", "selector limit exceeded at " + name, name);
        --remaining;

        auto* test = evidence ? &evidence->emplace_back() : nullptr;
        const auto rejected = rejectedBy(rules.selection(name), test, depth + 1);
        if (!rejected.empty() && rejected != name) continue;
        if (!rules.hasClause(name)) {
            if (rejected.empty()) return true;
            continue;
        }

        const auto& selected = decisions.at(origin).selected;
        const bool accepted = std::find(path.alternatives.begin(), path.alternatives.end(), selected)
                              != path.alternatives.end();
        if (test) {
            auto& result = test->back();
            for (const auto& choice : path.alternatives) {
                if (rules.symbols.origin(choice) == origin) result.requested.push_back(choice);
            }
            if (result.requested.size() > 1) result.name = origin;
            result.outcome = accepted ? Outcome::satisfied : Outcome::failed;
        }
        if (accepted) return true;
    }
    return false;
}

std::string SelectionRun::rejectedBy(const strata::Selection& path, Path* trace, std::size_t depth) {
    if (trace) {
        trace->clear();
        trace->push_back({path.model});
        for (const auto& name : path.filters) trace->push_back({name});
        if (!path.action.empty()) trace->push_back({path.action});
    }

    std::size_t next = 0;
    const auto checked = [&](bool accepted) {
        if (trace) {
            auto& step = trace->at(next++);
            step.outcome = accepted ? strata::Outcome::satisfied : strata::Outcome::failed;
        }
        return accepted;
    };

    const auto [source, first] = sources.try_emplace(path.model, false);
    if (first) source->second = rules.catalog.is(evaluation.lookup(id).definition, path.model);
    if (!checked(source->second)) return path.model;

    std::vector<Path> sourcesChecked;
    if (!path.alternatives.empty() && !any(path, trace ? &sourcesChecked : nullptr, depth)) {
        const auto& owner = path.filters.empty() ? path.action : path.filters.front();
        if (trace) trace->at(next).sources = std::move(sourcesChecked);
        return "^" + rules.selector(owner);
    }

    for (const auto& name : path.filters) {
        auto* step = trace ? &trace->at(next) : nullptr;
        const auto accepted = matches(name, step, depth);
        if (step && !sourcesChecked.empty()) step->sources.swap(sourcesChecked);
        if (!checked(accepted)) return name;
    }

    if (trace && !sourcesChecked.empty()) trace->at(next).sources = std::move(sourcesChecked);
    if (!path.action.empty() && !checked(rules.permits(path.action))) return path.action;
    return {};
}

} // namespace strata

std::string Rulebook::rejectedBy(const strata::Selection& path, const InstanceId& id,
                                 const Evaluation& evaluation, std::vector<strata::Requirement>* trace) const {
    return strata::SelectionRun{*this, id, evaluation}.rejectedBy(path, trace);
}

} // namespace strix
