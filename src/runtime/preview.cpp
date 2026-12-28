// Project one checked change. Only a real membership change can affect
// a dependent target, and no live records are modified by the projection.
#include "runtime/world.hpp"
#include "runtime/subjects/depth.hpp"
#include "runtime/selection/selection.hpp"
#include "language/universe/universe.hpp"

#include <algorithm>
#include <set>
#include <utility>

namespace strix {

// Resolve the authored names against the same immutable declarations that
// governed this invocation, even after the World links additional sources.
const Binding& Change::mutation() const {
    const auto& rules = *admission.rules;
    return required(rules.declaration(action()), rules.role(action()).expression);
}

const expression::Function* Change::policy() const {
    const auto& rules = *admission.rules;
    const auto& key = rules.role(action()).result;
    if (key.empty()) return nullptr;

    const auto& type = rules.declaration(action()).parent;
    return &rules.universe->policy(type, key);
}

Preview World::preview(const std::string& action, const InstanceId& id,
                       const std::vector<Scalar>& arguments) const {
    Staged pending;
    return project(action, id, arguments, Execution::preview, pending);
}

struct Examined {
    std::set<std::string> selectors;
    std::set<std::string> actions;
};

static void compare(const std::string& field, const Rulebook& rules, const InstanceId& id,
                    const Evaluation& live, const Evaluation& projected, Preview* report, Examined& seen,
                    const std::vector<std::string>& models, const std::vector<std::string>& observers) {
    strata::SelectionRun current{rules, id, live};
    strata::SelectionRun proposed{rules, id, projected};
    rules.followField(models, field, [&](strata::Impact item) {
        if (!seen.selectors.insert(item.selector).second) return false;

        // Before a write only unresolved coverage needs a live check. Walk
        // through refinements without forcing unrelated ordinary predicates.
        if (!report) {
            const auto& group = rules.branches.at(rules.symbols.origin(item.selector));
            const auto& bindings = rules.declaration(item.selector).bindings;
            const auto relationship = std::any_of(bindings.begin(), bindings.end(), [](const Binding& field) {
                return !field.arrow.empty();
            });
            if (relationship || group.coverage == strata::Branches::Coverage::unknown) {
                proposed.rejectedBy(rules.selection(item.selector));
            }
            return true;
        }

        const auto path = rules.selection(item.selector);
        const auto before = current.rejectedBy(path);
        const auto after = proposed.rejectedBy(path);
        if (before.empty() == after.empty()) return false;

        const bool matches = after.empty();
        MembershipChange change{item.selector, matches, {}, matches ? before : after, id};
        for (const auto& target : item.actions) {
            if (!seen.actions.insert(target).second) continue;
            const auto admission = rules.selection(target);
            if (current.rejectedBy(admission).empty() != proposed.rejectedBy(admission).empty()) {
                change.actions.push_back(target);
            }
        }
        report->membership.push_back(std::move(change));
        return true;
    }, observers);
}

// Direct actions and zone transfers publish the same checked projection. No
// validation observes a partially updated record or an intermediate location.
World::Staged World::stage(std::vector<Assignment>& writes, const std::string& origin,
                           Preview* report, const Movement* movement) const {
    Staged staged;
    const bool relocating = movement && !movement->withinZone();
    if (writes.empty() && !relocating) return staged;

    std::set<std::pair<InstanceId, std::string>> destinations;
    for (auto& write : writes) {
        const auto& current = instance(write.subject);
        const auto* field = current.find(write.field);
        const auto* value = field ? std::get_if<Scalar>(field) : nullptr;
        const auto path = write.subject.name + "." + write.field;
        if (!value || value->index() != write.value.index() || std::holds_alternative<Reference>(*value)) {
            throw runtimeFailure("InvalidOperand", "invalid transfer write at " + path, path);
        }
        if (!destinations.emplace(write.subject, write.field).second) {
            throw runtimeFailure("Contradiction", "duplicate mutation of " + path, origin);
        }

        write.before = *value;
        auto& item = staged.records.try_emplace(write.subject, current).first->second;
        item.assign(write.field, write.value);
    }

    const auto live = evaluation();
    auto projected = live;
    // Ordinary predicates need only the record overlay. A nested action or
    // relationship question needs the whole checked state, including zones.
    projected.world = [&]() -> const WorldView& {
        if (!staged.successor) {
            staged.successor = std::make_unique<World>(*this);
            Staged changes;
            changes.records = staged.records;
            staged.successor->commit(changes, movement);
        }
        return *staged.successor;
    };
    projected.lookup = [&](const InstanceId& id) -> const Instance& {
        const auto found = staged.records.find(id);
        return found == staged.records.end() ? instance(id) : found->second;
    };
    const bool changesLocation = relocating && !movement->location.empty();
    if (changesLocation) {
        projected.relationship = [&](const InstanceId& id, const std::string& key) -> std::optional<InstanceId> {
            if (id == movement->member && key == movement->location) return movement->destination.id;
            return live.relationship(id, key);
        };
    }

    std::map<InstanceId, Examined> seen;
    const auto check = [&](const InstanceId& id, const std::string& field) {
        const auto observers = book->observers(id, field);
        compare(field, *book, id, live, projected, report, seen[id], {instance(id).definition}, observers);
        if (observers.empty()) return;

        for (const auto& [other, object] : objects) {
            if (other == id) continue;
            compare(field, *book, other, live, projected, report, seen[other], {}, observers);
        }
    };
    if (changesLocation) check(movement->member, movement->location);
    for (const auto& write : writes) check(write.subject, write.field);
    validate(projected, origin);
    return staged;
}

void World::commit(Staged& staged, const Movement* movement) {
    if (staged.successor) {
        *this = std::move(*staged.successor);
        return;
    }
    if (movement) locations.commit(*movement);
    for (auto& [id, item] : staged.records) {
        auto& current = objects.at(id);
        current.fields.swap(item.fields);
        current.originals.swap(item.originals);
    }
}

Preview World::project(const std::string& action, const InstanceId& id,
                       const std::vector<Scalar>& arguments, Execution mode, Staged& pending) const {
    const EvaluationDepth depth(action);
    if (admission) admission(*this);

    // A zone-bound action still needs the same legal actor as an iterator.
    if (transfer(action) && book->performs(action, strata::Effect::update)) {
        routeFor(*this, {action}, id);
    }

    Preview result{propose(action, id, arguments), {}};
    if (!book->clauses.at(action).steps.empty()) {
        pending.successor = ordered(result.change, mode);
        return result;
    }

    auto writes = result.change.assignments();
    const auto origin = action + "." + result.change.mutation().key;
    pending = stage(writes, origin, mode == Execution::preview ? &result : nullptr);
    return result;
}

} // namespace strix
