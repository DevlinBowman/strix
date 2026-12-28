// Resolve the operation assigned to this particular actor on each request.
// Ordinary actions keep their admission, projection and mutation policies.
#include "runtime/world.hpp"
#include "language/universe/universe.hpp"

namespace strix {

void World::openZone(std::optional<InstanceId> owner, const InstanceId& zone, std::vector<InstanceId> members) {
    if (book->invariants.empty()) {
        attachZone(owner, zone, std::move(members));
        return;
    }

    World candidate = *this;
    candidate.attachZone(owner, zone, std::move(members));
    candidate.validate(candidate.evaluation());
    locations = std::move(candidate.locations);
}

void World::attachZone(std::optional<InstanceId> owner, const InstanceId& zone, std::vector<InstanceId> members) {
    const auto& name = instance(zone).definition;
    if (owner) {
        const auto& actor = instance(*owner);
        if (actor.find(name) || book->catalog.read(actor.definition, name).derived) {
            throw runtimeFailure("Contradiction", "field already exists at " + owner->name + "." + name, owner->name + "." + name);
        }
    }

    for (const auto& member : members) instance(member);
    locations.open({zone, owner, name, std::move(members)});
}

void World::bindTransfer(const std::string& name, Transfer transfer) {
    book->symbols.require(name);
    if (book->performs(name, strata::Effect::update)) {
        if (!book->clauses.at(name).steps.empty()) {
            throw runtimeFailure("InvalidDeclaration", "an ordered action cannot supply a field-only transfer", name);
        }
        // An assigned action supplies the write. The zone supplies the
        // permitted actor and the member list used for command discovery.
        if (transfer.from != transfer.to || transfer.recipient || transfer.pick != Transfer::Pick::chosen ||
            transfer.effect || !transfer.eligible.empty() || !transfer.choice.empty()) {
            throw runtimeFailure("InvalidDeclaration", "expected a same-zone action binding for " + name, name);
        }
        transfer.eligible = name;
        transfer.effect = [name](const World& state, const Movement& move, const std::vector<Scalar>& inputs) {
            const auto change = state.propose(name, move.member, inputs);
            return change.assignments();
        };
    } else if (!book->catalog.instantiable(name)) {
        throw runtimeFailure("Undefined", "unknown transfer " + name, name);
    }

    if (!transfer.recipient && transfer.from == transfer.to && !transfer.effect) {
        throw runtimeFailure("InvalidDeclaration", name + " requires different zones", name);
    }

    const auto added = transfers.emplace(name, std::move(transfer));
    if (!added.second) throw runtimeFailure("InvalidDeclaration", "duplicate transfer " + name, name);
}

static const Reference* assignment(const Value* value) {
    const auto* scalar = value ? std::get_if<Scalar>(value) : nullptr;
    return scalar ? std::get_if<Reference>(scalar) : nullptr;
}

std::map<std::string, const Transfer*> World::transfersFrom(const InstanceId& zone, const InstanceId& member) const {
    const auto& source = locations.all().at(zone);
    std::map<std::string, const Transfer*> options;

    for (const auto& [actor, object] : instances()) {
        if (source.owner && !(source.owner == actor)) continue;

        for (const auto& [slot, value] : object.fields) {
            const auto* rule = assignment(&value);
            if (!rule) continue;

            const auto* route = transfer(rule->name);
            if (!route || route->from != source.name) continue;
            if (!locations.forActor(route->recipient.value_or(actor), route->to)) continue;
            if (route->allows && !route->allows(*this, actor, member)) continue;
            if (!route->eligible.empty() && !matches(route->eligible, member)) continue;

            options.emplace(actor.name + "." + slot, route);
        }
    }
    return options;
}

const Reference& World::assigned(const InstanceId& actor, const std::string& slot) const {
    const auto& subject = instance(actor);
    const auto* rule = assignment(subject.find(slot));
    const auto address = actor.name + "." + slot;
    if (!rule) throw runtimeFailure("Unbound", "no assigned operation at " + address, address);

    book->symbols.require(rule->name);
    return *rule;
}

const Transfer* World::transfer(const std::string& name) const {
    const auto route = transfers.find(name);
    return route == transfers.end() ? nullptr : &route->second;
}

Performance World::perform(const InstanceId& actor, const std::string& slot,
                           const std::optional<InstanceId>& target, Execution mode,
                           const std::vector<Scalar>& arguments) {
    ActionRequest input{{assigned(actor, slot).name, actor, slot}, target, arguments};
    return mode == Execution::preview ? preview(input).result : apply(input).result;
}

Invocation World::preview(const ActionRequest& input, Projection scope) const {
    // A yes/no question needs the same staged writes and validation as play.
    // Only an inspection requests the full before/after membership report.
    Staged pending;
    const auto mode = scope == Projection::admission ? Execution::apply : Execution::preview;
    Invocation result{project(input, mode, pending), input.arguments, Execution::preview};
    if (scope == Projection::world && pending.successor) {
        result.projected = std::move(pending.successor);
    } else if (scope == Projection::world) {
        auto next = std::make_shared<World>(*this);
        next->commit(pending, std::get_if<Movement>(&result.result.effect));
        result.projected = std::move(next);
    }
    return result;
}

Invocation World::advance(const ActionRequest& input, Execution mode) {
    Staged pending;
    Invocation result{project(input, mode, pending), input.arguments, mode};
    commit(pending, std::get_if<Movement>(&result.result.effect));
    return result;
}

Performance World::project(const ActionRequest& input, Execution mode, Staged& pending) const {
    const auto& [action, target, arguments] = input;
    const auto& [name, actor, slot] = action;
    const auto address = action.address();
    if (const auto* route = assignedRoute(*this, action)) {
        if (admission) admission(*this);

        const bool authored = book->performs(name, strata::Effect::update);
        if (!authored && !arguments.empty() && route->choice.empty()) {
            throw runtimeFailure("InvalidArity", address + " takes no further inputs", address);
        }

        auto movement = locations.propose(actor, *route, target);
        if (const auto* policy = book->universe->collectionPolicy()) movement.location = policy->location;

        if (route->allows && !route->allows(*this, actor, movement.member)) {
            throw runtimeFailure("UnsatisfiedRequirement", address + " cannot move " + movement.member.name, address);
        }

        if (!authored && !route->eligible.empty()) {
            auto check = eligibility(route->eligible, movement.member);
            if (!check.accepted()) throw Refusal(std::move(check));
        }

        if (route->effect) {
            try {
                movement.writes = route->effect(*this, movement, arguments);
            } catch (Failure& failure) {
                auto& finding = failure.diagnostic;
                if (finding.change.empty()) finding.change = address;
                if (finding.subject.empty()) finding.subject = movement.member.name;
                throw;
            }
        }
        if (!authored) {
            // Only a linked mutation can replace a typed live relationship.
            for (const auto& write : movement.writes) {
                if (!std::holds_alternative<InstanceId>(write.value)) continue;
                const auto path = write.subject.name + "." + write.field;
                throw runtimeFailure("InvalidOperand", "invalid transfer write at " + path, path);
            }
        }

        const auto origin = authored ? name + "." + book->role(name).expression : address;
        pending = stage(movement.writes, origin, nullptr, &movement);

        return {actor, slot, {name}, std::move(movement)};
    }

    if (!slot.empty() && !book->performs(name, strata::Effect::update)) {
        throw runtimeFailure("InvalidOperand", address + " does not designate an operation", address);
    }
    if (!target) throw runtimeFailure("InvalidArity", address + " needs a target", address);

    auto result = project(name, *target, arguments, mode, pending);
    if (mode == Execution::apply) return {actor, slot, {name}, std::move(result.change)};
    return {actor, slot, {name}, std::move(result)};
}

} // namespace strix
