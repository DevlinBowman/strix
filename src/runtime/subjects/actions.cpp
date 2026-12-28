// Select members once, then let each invocation observe the preceding changes.
// Resolve implicit zone operations through the same legal routes as the inspector.
#include "runtime/subjects/actions.hpp"
#include "runtime/subjects/batch.hpp"

namespace strix {

const Transfer* assignedRoute(const World& world, const Operation& operation) {
    const auto& [name, actor, slot] = operation;
    if (slot.empty()) {
        if (!actor.name.empty()) {
            throw runtimeFailure("InvalidOperand", "expected an operation slot on " + actor.name, actor.name);
        }

        // A bare authored action checks its implicit route at proposal time,
        // once the target is known. A host transfer needs an explicit actor.
        if (world.transfer(name) && !world.rules().performs(name, strata::Effect::update)) {
            throw runtimeFailure("Indeterminate", "choose an actor for " + name, name);
        }
        return nullptr;
    }

    if (world.assigned(actor, slot).name != name) {
        const auto path = actor.name + "." + slot;
        throw runtimeFailure("UnsatisfiedRequirement", path + " does not designate " + name, path);
    }

    return world.transfer(name);
}

Operation operation(const World& world, const std::string& address) {
    if (!addressPath(address)) return {address};

    auto path = world.address(address);
    if (path.fields.size() != 1) return {address};
    if (path.kind == Address::Kind::local) {
        const auto value = world.resolve(path.root).contents(path.root);
        const auto* item = std::get_if<Scalar>(&value);
        const auto* id = item ? std::get_if<InstanceId>(item) : nullptr;
        if (!id) throw runtimeFailure("InvalidOperand", "expected an instance at " + path.root, path.root);
        path.root = id->name;
    } else if (path.kind != Address::Kind::instance) {
        return {address};
    }

    const InstanceId actor{path.root};
    const auto& slot = path.fields.front();
    return {world.assigned(actor, slot).name, actor, slot};
}

std::optional<Operation> iteratorAction(const World& world, const std::string& word) {
    if (!symbol(word)) return {};
    const auto executable = [&](const std::string& name) {
        return world.rules().performs(name, strata::Effect::update) || world.transfer(name);
    };
    if (executable(word)) return Operation{word};

    // A dotted operand may simply read a field in a Boolean predicate.
    const auto path = world.address(word);
    if (path.fields.size() != 1) return {};
    if (path.kind != Address::Kind::instance && path.kind != Address::Kind::local) return {};

    const auto field = world.resolve(word);
    const auto* value = field.value ? std::get_if<Scalar>(&*field.value) : nullptr;
    const auto* rule = value ? std::get_if<Reference>(value) : nullptr;
    if (!rule || !executable(rule->name)) return {};

    return operation(world, word);
}

Operation routeFor(const World& world, const Operation& action, const InstanceId& member) {
    if (!action.slot.empty()) return action;
    const auto* transfer = world.transfer(action.name);
    if (!transfer) return action;

    const auto* zone = world.zones().containing(member);
    std::string choice;
    if (zone) {
        for (const auto& [address, route] : world.transfersFrom(zone->id, member)) {
            if (route != transfer) continue;
            if (!choice.empty()) throw runtimeFailure("Indeterminate", "ambiguous " + action.name + " for " + member.name, action.name);
            choice = address;
        }
    }

    if (choice.empty()) throw runtimeFailure("UnsatisfiedRequirement", "no available " + action.name + " for " + member.name, action.name);
    return operation(world, choice);
}

std::size_t World::each(const Request& source, Execution mode, const Iteration& run) {
    return Batch::each(*this, source, mode, [&](Batch& staged, const Scalar& item) {
        run(staged.state, item);
    });
}

std::size_t Batch::each(World& world, const Request& source, Execution mode, const Visit& step) {
    if (!source.projection.empty()) throw runtimeFailure("InvalidOperand", "an action must end the request");
    if (source.capture) throw runtimeFailure("InvalidOperand", "cannot capture an action");

    return run(world, mode, [&](Batch& staged) {
        const auto subject = staged.state.prepare(source, true);
        const auto selection = staged.state.locate(subject, source.path).contents(source.path);
        const auto visit = [&](const auto& items) {
            for (const auto& item : items) step(staged, item);
            return items.size();
        };

        if (const auto* ids = std::get_if<InstanceList>(&selection)) return visit(*ids);
        if (const auto* ordered = std::get_if<Ordered>(&selection)) return visit(*ordered);
        if (const auto* numbers = std::get_if<NumberList>(&selection)) return visit(*numbers);
        throw runtimeFailure("InvalidOperand", "expected a population of live individuals");
    });
}

} // namespace strix
