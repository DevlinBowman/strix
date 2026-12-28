// File output and session output use the same read-only evaluation, including random draws.
#include "application/session/session.hpp"
#include "inspection/annotations.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"

namespace strix::session {

static void inspectValue(Outputs& result, const World& world, const Binding& entry, bool newline) {
    if (inspection::annotationAddress(entry.value)) {
        result.push_back({inspection::annotation(world, entry.value), newline});
        return;
    }

    auto query = request(entry.value, entry.at);
    const auto check = [&](const Binding& source) {
        const auto verb = source.value.substr(0, source.value.find_first_of(" \t"));
        if (iteratorAction(world, verb)) entry.at.fail(entry.key + " cannot run an action");
    };
    check(entry);
    for (const auto& step : query.predicates) {
        if (step.key == ">>") check(step);
    }

    World snapshot = world;
    if (!query.predicates.empty()) {
        const auto& last = query.predicates.back();
        const auto verb = last.value.substr(0, last.value.find_first_of(" \t"));
        if (last.key == ">>" && library::output(verb)) {
            if (entry.key != library::canonical(verb)) entry.at.fail("expected a single output operation");
            if (!query.projection.empty()) entry.at.fail(entry.key + " must end the request");

            const auto words = expression::tokens(last.value, entry.at);
            if (words.size() != 2 || words.back() != "_") entry.at.fail("expected >> " + entry.key + " _");

            query.predicates.pop_back();
            snapshot.each(query, Execution::preview, [&](World&, const Scalar& item) {
                result.push_back({item, newline});
            });
            return;
        }
    }
    result.push_back({snapshot.answer(query), newline});
}

Outputs output(const World& world, const std::vector<Binding>& statements) {
    Outputs result;
    for (const auto& entry : statements) {
        const auto* operation = library::find(entry.key);
        if (!operation || operation->output == library::Output::none) entry.at.fail("expected an output operation");

        inspectValue(result, world, entry, operation->output == library::Output::line);
    }
    return result;
}

} // namespace strix::session
