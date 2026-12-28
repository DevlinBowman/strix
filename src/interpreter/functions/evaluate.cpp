// Supply a shared frame for the result of a function or all mutations of an
// action. Ordinary calls and proposals use the same argument checks.
#include "interpreter/functions/frame.hpp"

namespace strix::expression {

// Bind and check the invocation once, whether it supplies a value or several mutations.
static Frame prepare(Engine& engine, const Function& function, const std::vector<Value>& arguments,
                     const std::vector<Deferred>& deferred) try {
    const auto& name = function.name;
    const auto* symbol = engine.context.symbols.find(name);
    // Anonymous predicates on heterogeneous populations have no model symbol.
    if (!symbol && !(function.subject && name == "_")) function.at.fail("unlinked function " + name, "InvalidOperand", Phase::runtime);
    if (symbol && symbol->issue) engine.context.symbols.require(name);
    if (arguments.size() + deferred.size() != function.parameters.size()) {
        function.at.fail(function.arityError(), "InvalidArity", Phase::runtime);
    }

    Frame frame{engine, function, {}, {}, {}};
    frame.cache.resize(function.nodes.size());
    frame.reading.resize(function.nodes.size());
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        frame.supply(function.parameters[i], arguments[i]);
    }

    for (std::size_t i = 0; i < deferred.size(); ++i) {
        const auto& parameter = function.parameters[arguments.size() + i];
        frame.pending.emplace(parameter.slot, std::make_pair(parameter, deferred[i]));
    }

    return frame;
} catch (Failure& failure) {
    auto& finding = failure.diagnostic;
    if (finding.origin.path.empty()) {
        for (const auto& input : function.parameters) {
            const auto& node = function.nodes[input.slot];
            if (node.at.line != finding.origin.at.line || node.at.file != finding.origin.at.file) continue;

            engine.context.symbols.explain(finding, function.name, node.site);
            break;
        }
        if (finding.origin.path.empty()) engine.context.symbols.explain(finding, function.name, {});
    }
    throw;
}

Value Engine::invoke(const Function& function, const std::vector<Value>& arguments, std::size_t depth,
                      const std::vector<Deferred>& deferred) {
    if (function.action()) {
        function.at.fail("an action requires a proposal", "InvalidOperand", Phase::runtime);
    }

    auto frame = prepare(*this, function, arguments, deferred);
    const auto value = frame.read(function.result, depth);
    check(value, function.output, function.name + " result", function.at);
    return value;
}

} // namespace strix::expression

namespace strix {

// Check the parent's parameters once on admission. Only each child's
// operand expressions are evaluated against the state reached so far.
Evaluation::ReadStep Evaluation::steps(const expression::Function& body,
                                       const std::vector<Scalar>& arguments) const {
    expression::Engine engine{*this};
    const std::vector<Value> values(arguments.begin(), arguments.end());
    auto frame = expression::prepare(engine, body, values, {});
    return [&body, inputs = std::move(frame.cache)](const Evaluation& view, expression::Slot slot) {
        expression::Engine next{view};
        expression::Frame child{next, body, inputs, std::vector<bool>(inputs.size()), {}};
        return Value{child.read(slot, 0)};
    };
}

std::vector<MutationValue> Evaluation::mutations(const expression::Function& body,
                                                 const std::vector<Scalar>& arguments) const {
    if (!body.steps.empty()) body.at.fail("ordered changes need a staged World", "InvalidOperand", Phase::runtime);
    expression::Engine engine{*this};
    const std::vector<Value> values(arguments.begin(), arguments.end());
    auto frame = expression::prepare(engine, body, values, {});
    std::vector<MutationValue> results;
    results.reserve(body.mutations.size());

    for (const auto& mutation : body.mutations) {
        const auto& field = body.nodes[mutation.destination];
        auto& result = results.emplace_back(MutationValue{field.text, {}});
        engine.reads = &result.reads;
        try {
            const auto& value = frame.read(mutation.result, 0);
            engine.check(value, field.type, body.name + " result", field.at);
            result.proposed = std::get<Scalar>(value);
        } catch (const expression::Overflow& overflow) {
            throw Failure(overflow.diagnostic, "integer overflow on " + field.text);
        }
    }
    return results;
}

Scalar Evaluation::call(const std::string& name, const std::vector<Scalar>& arguments,
                        const std::vector<Deferred>& deferred, std::vector<FieldRead>* reads) const {
    const auto result = callValue(name, {arguments.begin(), arguments.end()}, deferred, reads);
    const auto* scalar = std::get_if<Scalar>(&result);
    if (!scalar) throw runtimeFailure("IncompatibleType", name + " returned a collection, expected a scalar", name);
    return *scalar;
}

Value Evaluation::callValue(const std::string& name, const std::vector<Value>& arguments,
                            const std::vector<Deferred>& deferred, std::vector<FieldRead>* reads) const {
    if (const auto* native = library::find(name)) {
        if (!deferred.empty()) throw runtimeFailure("InvalidOperand", "standard operations require concrete arguments", name);
        return expression::Engine{*this, reads}.native(*native, arguments, {"<call>"});
    }

    const auto found = functions.find(name);
    if (found == functions.end()) throw runtimeFailure("Undefined", "unknown function " + name, name);
    return evaluateValue(found->second, arguments, reads, deferred);
}

Scalar Evaluation::evaluate(const expression::Function& body, const std::vector<Scalar>& arguments,
                            std::vector<FieldRead>* reads, const std::vector<Deferred>& deferred) const {
    const auto result = evaluateValue(body, {arguments.begin(), arguments.end()}, reads, deferred);
    const auto* scalar = std::get_if<Scalar>(&result);
    if (!scalar) body.at.fail(body.name + " returned a collection, expected a scalar", "InvalidOperand", Phase::runtime);
    return *scalar;
}

Value Evaluation::evaluateValue(const expression::Function& body, const std::vector<Value>& arguments,
                                std::vector<FieldRead>* reads, const std::vector<Deferred>& deferred) const {
    return expression::Engine{*this, reads}.invoke(body, arguments, 0, deferred);
}

} // namespace strix
