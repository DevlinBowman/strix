// Supply live inputs and capture observations when the interpreter evaluates a linked expression.
#include "runtime/world.hpp"

namespace strix {

Scalar World::evaluate(const Binding& entry) const {
    const auto value = evaluateValue(entry);
    const auto* item = std::get_if<Scalar>(&value);
    if (!item) entry.at.fail("expected a scalar expression", "InvalidOperand", Phase::runtime);
    return *item;
}

Value World::evaluateValue(const Binding& entry, CallTrace* trace, const Scalar* current) const {
    return compute(computation(entry, current), trace);
}

Value World::compute(const InlineExpression& plan, CallTrace* trace) const {
    auto symbols = book->symbols;
    symbols.declareQuery(plan.body.name);
    auto view = evaluation(trace ? &trace->result.decisions : nullptr).withSymbols(symbols);
    const auto inputs = defer(plan);
    if (!trace) return view.evaluateValue(plan.body, {}, nullptr, inputs);

    view.onCall = [&](const std::string& name, const std::vector<Value>& arguments) {
        if (!book->functions.count(name)) return;
        for (const auto& argument : arguments) {
            const auto* scalar = std::get_if<Scalar>(&argument);
            if (!scalar) return;
            trace->arguments.push_back(*scalar);
        }
        trace->function = name;
    };

    auto result = view.evaluateValue(plan.body, {}, &trace->result.reads, inputs);
    if (const auto* item = std::get_if<Scalar>(&result)) trace->result.value = *item;
    else trace->function.clear();
    return result;
}

// Bind the root once. Each evaluation reads it on demand against its own
// World, sharing that answer only among candidates of this one selection.
std::vector<Deferred> World::defer(const InlineExpression& test) const {
    std::vector<Deferred> values;
    for (const auto& input : test.inputs) {
        auto cache = std::make_shared<std::optional<Location>>();
        values.emplace_back([this, input, cache](const Evaluation& view) {
            const auto& state = view.world ? dynamic_cast<const World&>(view.world()) : *this;
            if (&state != this) return input(state);
            if (!*cache) *cache = input(*this);
            return **cache;
        });
    }
    return values;
}

} // namespace strix
