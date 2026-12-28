// Stage authored calls in order. Only an ordinary refusal can be skipped,
// and the enclosing action owns publication of the entire result.
#include "runtime/subjects/batch.hpp"
#include "runtime/operations/application.hpp"

namespace strix {
namespace {

struct Children {
    Batch& batch;
    Composition& result;
    std::size_t row;
    const Source& at;

    bool attempt(const Application& held, bool required) {
        const auto request = actions::complete(batch.state, held, at);
        try {
            auto child = batch.step(request);
            result.attempts.push_back({row, held, std::move(child)});
            return true;
        } catch (const Failure& failure) {
            if (required || failure.diagnostic.type != "UnsatisfiedRequirement") throw;

            result.attempts.push_back({row, held, failure.diagnostic});
            return false;
        }
    }

    void first(const Ordered& candidates) {
        if (candidates.empty()) at.fail("no alternatives to try", "UnsatisfiedRequirement", Phase::runtime);

        for (const auto& item : candidates) {
            if (attempt(specified(item, at), &item == &candidates.back())) return;
        }
    }
};

} // namespace

std::unique_ptr<World> World::ordered(Change& change, Execution mode) const {
    const auto& name = change.action();
    const auto& body = book->clauses.at(name);
    std::vector<Scalar> arguments{change.admission.subject};
    arguments.insert(arguments.end(), change.arguments.begin(), change.arguments.end());
    const auto read = evaluation().steps(body, arguments);

    Batch staged(*this, mode);
    auto children = std::make_shared<Composition>();
    for (std::size_t i = 0; i < body.steps.size(); ++i) {
        const auto& step = body.steps[i];
        const auto& expression = body.nodes[step.result];
        const auto row = i + 1;
        Children run{staged, *children, row, expression.at};
        try {
            const auto value = read(staged.state.evaluation(), step.result);
            const bool required = step.acceptance == expression::Step::required;
            if (step.acceptance == expression::Step::first) {
                run.first(std::get<Ordered>(value));
            } else if (const auto* requests = std::get_if<Ordered>(&value)) {
                // Bind the row once, then admit each request against the
                // staged result of all preceding requests.
                for (const auto& request : *requests) run.attempt(specified(request, expression.at), required);
            } else {
                run.attempt(specified(value, expression.at), required);
            }
        } catch (Failure& failure) {
            auto& finding = failure.diagnostic;
            const auto path = name + "." + change.mutation().key + "[" + std::to_string(row) + "]";
            finding.dependencies.push_back({Layer::world, path, expression.at});
            for (const auto& prior : children->attempts) {
                const auto label = std::holds_alternative<Invocation>(prior.outcome) ? "staged" : "refused";
                finding.facts.push_back({label, prior.request});
            }
            throw;
        }
    }

    staged.state.validate(staged.state.evaluation(), name);
    change.composition = std::move(children);
    return std::make_unique<World>(std::move(staged.state));
}

} // namespace strix
