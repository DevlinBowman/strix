// Allocate world-local identities independently of model names and display names.
// Only a successful, fully checked request can change the live population.
#include "runtime/world.hpp"

#include <stdexcept>
#include <utility>

namespace strix {

InstanceId World::allocate(const Declaration& request) {
    InstanceId id{request.name};
    if (request.name == "_") {
        do {
            id.name = "i" + std::to_string(++sequence);
        } while (objects.count(id) || deferred.count(id) || names.count(id.name) || book->symbols.find(id.name));
    } else if (objects.count(id) || deferred.count(id) || names.count(id.name)) {
        request.at.fail("duplicate instance " + id.name, "InvalidDeclaration", Phase::runtime);
    }

    return id;
}

InstanceId World::instantiate(const Declaration& request) {
    const auto add = [&](World& world) {
        const auto id = world.realize(request);
        world.opened.emplace(id, Origin{world.opening.size(), false});
        world.opening.push_back(request);
        return id;
    };
    if (book->invariants.empty()) return add(*this);

    World candidate = *this;
    const auto id = add(candidate);
    candidate.validate(candidate.evaluation());

    *this = std::move(candidate);
    return id;
}

InstanceId World::realize(const Declaration& request) {
    book->symbols.require(request.parent);
    if (locations.shared(request.parent)) request.at.fail("duplicate shared zone " + request.parent, "InvalidDeclaration", Phase::runtime);

    auto fields = book->catalog.realize(request, [&](const std::string& name) {
        const auto other = objects.find({name});
        return other == objects.end() ? std::string{} : other->second.definition;
    });

    const auto id = allocate(request);
    objects.emplace(id, Instance{request.parent, std::move(fields)});
    return id;
}

InstanceId World::create(const std::string& definition) {
    return instantiate({{"<create>"}, true, "_", definition, {}});
}

const Instance& World::instance(const InstanceId& id) const {
    const auto item = objects.find(id);
    if (item == objects.end()) {
        const auto waiting = deferred.find(id);
        if (waiting != deferred.end()) book->symbols.require(subject(opening.at(waiting->second)));
        throw runtimeFailure("Undefined", "unknown instance " + id.name, id.name);
    }

    return item->second;
}

std::vector<InstanceId> World::find(const std::string& name) const {
    const auto selection = book->selection(name);
    const auto context = evaluation();
    std::vector<InstanceId> ids;
    for (const auto& [id, subject] : objects) {
        if (book->rejectedBy(selection, id, context).empty()) ids.push_back(id);
    }
    return ids;
}

// Read a refusal from the requested membership back to its deciding check.
// An action veto says nothing negative about the subject's memberships.
std::string Eligibility::reason() const {
    if (accepted()) return {};
    const auto& request = steps.back().name;
    if (rejectedBy.front() == '^') return subject.name + " not (" + rejectedBy + ")";
    const bool action = rules->performs(request, strata::Effect::update);
    if (action && rejectedBy == request) return request + " rejected for " + subject.name;

    auto message = subject.name;
    for (auto step = steps.rbegin(); step != steps.rend(); ++step) {
        if (action && step == steps.rbegin()) continue;

        message += " not " + step->name;
        if (step->outcome == Outcome::failed) break;
        message += " <-";
    }
    return message;
}

Change World::propose(const std::string& action, const InstanceId& subject,
                      const std::vector<Scalar>& arguments) const {
    book->symbols.require(action);
    if (!book->performs(action, strata::Effect::update)) throw runtimeFailure("Undefined", "unknown action " + action, action);

    auto decision = eligibility(action, subject);
    if (!decision.accepted()) throw Refusal(std::move(decision));

    std::vector<strata::Proposal> writes;
    if (book->clauses.at(action).steps.empty()) writes = book->proposal(action, subject, evaluation(), arguments);
    return {std::move(writes), std::move(decision), arguments};
}

std::vector<Assignment> Change::assignments() const {
    std::vector<Assignment> result;
    for (const auto& write : writes) result.push_back({admission.subject, write.field, write.after});
    return result;
}

Change World::apply(const std::string& action, const InstanceId& subject,
                    const std::vector<Scalar>& arguments) {
    Staged pending;
    auto change = project(action, subject, arguments, Execution::apply, pending).change;
    commit(pending);
    return change;
}

} // namespace strix
