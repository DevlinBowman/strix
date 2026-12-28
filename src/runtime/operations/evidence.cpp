// Project the actual inputs, observations and changes of a single request
// into ordinary rows. No translation from terminal messages is involved.
#include "runtime/operations/application.hpp"
#include "language/sequences/combine.hpp"

namespace strix::actions {
namespace {

struct Rows {
    const Source& at;
    Ordered items;
    sequence::Extent size;

    void add(Ordered values) {
        auto row = sequence::pack(values, at);
        size.include(row, at);
        items.push_back(std::move(row));
    }

    void inputs(const Application::Data& data) {
        const auto& head = data.operation;
        add({std::string{"operation"}, Reference{head.name}});
        if (!head.slot.empty()) {
            add({std::string{"actor"}, head.actor});
            add({std::string{"slot"}, Atom{head.slot}});
        }

        Number index = 0;
        for (const auto& item : data.inputs) {
            ++index;
            if (item) add({index, *item});
            else add({std::string{"open"}, index});
        }
    }

    static const Change* action(const Invocation& result) {
        const auto& effect = result.result.effect;
        if (const auto* forecast = std::get_if<Preview>(&effect)) return &forecast->change;
        return std::get_if<Change>(&effect);
    }

    void steps(const Application& parent, const Invocation& result) {
        const auto* change = action(result);
        if (!change || !change->composition) return;

        for (const auto& step : change->composition->attempts) {
            const auto* refused = std::get_if<Diagnostic>(&step.outcome);
            const std::string status = refused ? refused->type : "Accepted";
            add({std::string{"step"}, parent, Number(step.row), step.request, status});
            if (!refused) steps(step.request, std::get<Invocation>(step.outcome));
        }
    }

    void accepted(const Application& request, const Invocation& result) {
        add({std::string{"type"}, std::string{"Accepted"}});
        steps(request, result);
    }

    void changes(const Invocation& result) {
        const auto& effect = result.result.effect;
        const auto& operation = result.result.operation;
        if (const auto* move = std::get_if<Movement>(&effect)) {
            if (!move->withinZone() && !move->location.empty()) {
                add({operation, move->member, Atom{move->location}, move->source.id, move->destination.id, move->destination.id});
            }
            for (const auto& row : move->writes) {
                add({operation, row.subject, Atom{row.field}, row.before, row.value, row.value});
            }
            return;
        }

        const auto& change = *action(result);
        if (change.composition) {
            for (const auto& step : change.composition->attempts) {
                if (const auto* accepted = std::get_if<Invocation>(&step.outcome)) changes(*accepted);
            }
        }
        for (const auto& row : change.writes) {
            add({operation, change.admission.subject, Atom{row.field}, row.before, row.proposed, row.after});
        }
    }

    void reason(const Diagnostic& finding) {
        add({std::string{"type"}, finding.type});
        add({std::string{"origin"}, finding.origin.path});
        add({std::string{"detail"}, finding.detail});
        for (const auto& dependency : finding.dependencies) {
            add({std::string{"dependency"}, dependency.path});
        }
        if (!finding.origin.at.file.empty()) {
            add({std::string{"file"}, finding.origin.at.file});
            add({std::string{"line"}, Number(finding.origin.at.line)});
        }
        for (const auto& fact : finding.facts) {
            if (fact.proposed) add({fact.path, fact.value, *fact.proposed});
            else add({fact.path, fact.value});
        }
    }
};

} // namespace

RecordedAction retain(const ActionRequest& input, const Invocation& result) {
    const Source at{"<execution>"};
    auto data = std::make_shared<RecordedAction::Data>();
    data->request = hold(input);

    Rows inputs{at, {}, {}};
    inputs.inputs(*data->request.data);
    data->inputs = std::move(inputs.items);

    Rows changes{at, {}, {}};
    changes.changes(result);
    data->changes = std::move(changes.items);

    Rows reason{at, {}, {}};
    reason.accepted(data->request, result);
    data->reason = std::move(reason.items);
    return {std::move(data)};
}

Value evidence(const World& world, const Application& held, const std::string& query, const Source& at) {
    Rows result{at, {}, {}};
    if (query == "?inputs") {
        result.inputs(*held.data);
    } else if (query == "?reason") {
        try {
            result.accepted(held, world.preview(complete(world, held, at)));
        } catch (const Failure& failure) {
            const auto& type = failure.diagnostic.type;
            if (type != "UnsatisfiedRequirement" && type != "InvariantViolation" && type != "Indeterminate") throw;
            result.reason(failure.diagnostic);
        }
    } else if (query == "?changes") {
        result.changes(world.preview(complete(world, held, at)));
    } else if (query == "?reads") {
        for (const auto& row : world.reads(complete(world, held, at))) {
            result.add({row.subject, Atom{row.field}, row.value});
        }
    } else {
        at.fail("unknown action question " + query, "Unsupported", Phase::runtime);
    }
    return std::move(result.items);
}

} // namespace strix::actions
