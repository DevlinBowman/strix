// Answer authored action questions through the same matcher and checked
// preview used for concrete calls. A projection lends out only a reader.
#include "runtime/operations/application.hpp"
#include "runtime/subjects/depth.hpp"
#include "language/sequences/combine.hpp"

namespace strix {

void World::check(const Application& request, const Source& at) const {
    actions::pattern(*this, request, at);
}

Invocation World::apply(const ActionRequest& input, const std::string& result) {
    if (result.empty()) return advance(input, Execution::apply);
    checkName(result);

    // Build the record from the actual invocation. An invalid result name
    // or a failure retaining its evidence must leave both bindings and play intact.
    World staged = *this;
    auto performed = staged.advance(input, Execution::apply);
    const auto event = actions::retain(input, performed);
    staged.names.insert_or_assign(result, Subject{Value{event}});
    *this = std::move(staged);
    return performed;
}

std::vector<FieldRead> World::reads(const ActionRequest& input) const {
    World observed = *this;
    observed.readLog = std::make_shared<std::vector<FieldRead>>();
    observed.preview(input);
    return std::move(*observed.readLog);
}

Value World::inquire(const Application& request, const std::string& query, const Source& at) const {
    const EvaluationDepth depth(request.data->operation.name);
    if (query != "?") return actions::evidence(*this, request, query, at);

    const auto pattern = actions::pattern(*this, request, at);
    if (!request.data->open()) return Scalar{actions::match(*this, pattern, {}, {}, Projection::admission)};

    Ordered answers;
    sequence::Extent size;
    actions::match(*this, pattern, [&](const ActionRequest& input, const Invocation&) {
        answers.emplace_back(actions::hold(input));
        size.include(answers.back(), at);
        return actions::Visit::next;
    }, {}, Projection::admission);
    return answers;
}

Value World::after(const Application& request, const Source& at, const Read& read) const {
    const EvaluationDepth depth(request.data->operation.name);
    const auto input = actions::complete(*this, request, at);
    const auto result = preview(input, Projection::world);
    return read(result.projected->evaluation());
}

} // namespace strix
