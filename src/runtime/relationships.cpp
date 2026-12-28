// Derive incoming relationships from a single live selection run. Only
// membership contributes to the subject's lineage, even when an action applies.
#include "runtime/world.hpp"
#include "runtime/selection/selection.hpp"

namespace strix {

Relationships World::relationships(const InstanceId& subject) const {
    Relationships result;
    result.lineage = book->lineage(instance(subject).definition);

    const auto context = evaluation();
    strata::SelectionRun run{*book, subject, context};
    for (const auto& name : book->order) {
        if (!book->selectsSubjects(name) || !book->symbols.find(name)->ready()) continue;

        try {
            if (!run.rejectedBy(book->selection(name)).empty()) continue;
        } catch (const Failure& error) {
            result.issues.emplace(book->symbols.origin(name), error);
            continue;
        }

        const auto& role = book->role(name);
        result.edges.push_back({name, role.subject, subject, role.effect});
        if (role.effect == strata::Effect::membership) result.lineage.push_back(name);
    }
    return result;
}

std::vector<std::string> World::applicable(const InstanceId& subject) const {
    const auto result = relationships(subject);
    if (!result.issues.empty()) throw result.issues.begin()->second;

    std::vector<std::string> names;
    for (const auto& edge : result.edges) names.push_back(edge.source);
    return names;
}

} // namespace strix
