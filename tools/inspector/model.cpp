// Project the current selection through the same inspectors as the prompt.
// History stores destinations only, so going back always reads current values.
#include "inspector/model.hpp"
#include "inspection/reports/inspect.hpp"
#include "application/session/session.hpp"

#include <sstream>
#include <utility>

namespace strix::browser {

Model::Model(World& world, ShowInstance show, std::shared_ptr<InputLog> inputs)
    : world(world), show(std::move(show)), log(inputs ? std::move(inputs) : std::make_shared<InputLog>()) {
    // Show the collections first, without filling the list with their contents.
    for (const auto& [id, zone] : world.zones().all()) {
        folds[Section::instances].emplace(Kind::instance, id.name);
    }
    refresh();
}

const inspection::Link* Model::current() const {
    return rows.empty() ? nullptr : &rows.at(cursor.index);
}

Report Model::detail() const {
    const auto* row = current();
    if (!row) return {};

    std::ostringstream out;
    const auto& [kind, name] = row->target;
    if (kind == Kind::input) return log->at(name).evidence;

    try {
        if (row->check) {
            const auto& check = *row->check;
            return trace(world.eligibility(check.rule, check.subject));
        }

        if (kind == Kind::symbol) {
            inspect(out, world.rules(), name);
        } else if (kind == Kind::supplied) {
            inspectUniverse(out, world.rules(), name);
        } else if (kind == Kind::opening) {
            const auto& request = *world.openingRequest({name});
            inspectOpening(out, request);
            const auto why = world.rules().symbols.problem(subject(request));
            if (!why.empty()) out << "\n" << why << '\n';
        } else {
            showSubject(out, world, show, {name});
        }

        const auto live = context(world, row->target, inspection::applicable(world, row->target));
        if (!live.empty()) out << '\n' << live;
    } catch (const std::runtime_error& error) {
        out << error.what() << '\n';
    }
    return {out.str()};
}

bool Model::canPreview() const {
    const auto* row = current();
    if (!row) return false;
    if (row->operation) return true;
    return row->check && world.rules().performs(row->check->rule, strata::Effect::update);
}

void Model::read(Report report, Mode view) {
    overlay = std::move(report);
    overlaySupplied = view == Mode::detail && current() && current()->target.kind == Kind::supplied;
    scroll = 0;
    mode = view;
}

void Model::propose(const std::string& arguments) {
    if (!canPreview()) {
        notice = "Open an action and select a live target.";
        return;
    }

    if (const auto& operation = current()->operation) {
        if (!operation->choice.empty() && arguments.empty()) {
            startInput(Mode::arguments);
            return;
        }

        proposed.reset();
        proposedInput = operation->input;
        if (!arguments.empty()) proposedInput += " " + arguments;
        read(log->submit(world, show, ":preview " + proposedInput), Mode::confirm);
        return;
    }

    const auto& check = *current()->check;
    const auto& body = world.rules().clauses.at(check.rule);
    if (body.parameters.size() > 1 && arguments.empty()) {
        startInput(Mode::arguments);
        return;
    }

    proposedInput = check.rule + " " + check.subject.name;
    if (!arguments.empty()) proposedInput += " " + arguments;

    auto report = log->run(":preview " + proposedInput, [&](InputRecord& record) {
        auto response = session::submit(world, proposedInput, Execution::preview);
        auto& effects = std::get<session::Effects>(response);
        auto& result = std::get<Preview>(effects.at(0).result.effect);
        record.previewed(result);

        std::ostringstream out;
        preview(out, result);
        proposed = std::move(result.change);
        return Report{out.str()};
    });
    read(std::move(report), Mode::confirm);
}

void Model::commit() {
    if (current() && current()->operation) {
        mode = Mode::list;
        log->submit(world, show, proposedInput);
        refresh(selected());
        notice = "Applied " + proposedInput;
        return;
    }

    if (!proposed) return;
    const auto change = std::move(*proposed);
    proposed.reset();
    mode = Mode::list;

    const auto& id = change.admission.subject;
    log->run(proposedInput, [&](InputRecord& record) {
        record.applied(world.apply(change.action(), id, change.arguments));
        return Report{};
    });
    refresh(selected());
    notice = "Applied " + change.action() + " " + id.name;
}

} // namespace strix::browser
