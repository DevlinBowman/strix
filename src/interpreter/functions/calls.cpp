// Evaluate named functions and supplied references with the same invocation checks and depth limit.
#include "interpreter/functions/frame.hpp"

namespace strix::expression {

// Resolve the callee in the same frame as its arguments. A retained
// reference grants exactly the authority of an ordinary function call.
Value Frame::call(const Node& node, std::size_t depth) {
    const auto& context = engine.context;
    const auto& at = node.at;
    auto name = node.text;
    std::optional<Evaluation> provider;
    if (node.callee) {
        const auto& target = single(*node.callee, depth);
        const auto* ref = std::get_if<Reference>(&target);
        if (!ref || ref->selected) at.fail(name + " is not a function", "InvalidOperand", Phase::runtime);
        name = ref->name;
        if (ref->layer == Layer::universe && context.symbols.layer != Layer::universe) {
            engine.identify(*ref, at);
            provider.emplace(context.provider());
        }
    }

    const auto& scope = provider ? *provider : context;
    if (node.callee) scope.symbols.require(name);
    const auto* native = provider ? nullptr : library::find(name);
    const auto found = scope.functions.find(name);
    if (!native && found == scope.functions.end()) {
        if (node.callee) at.fail("@" + name + " is not a function", "InvalidOperand", Phase::runtime);
        const auto owner = node.site == "->" ? function.name : function.name + "." + node.site;
        at.fail(owner + " -> " + name + " [undefined]", "Undefined", Phase::runtime);
    }

    std::vector<Value> inputs;
    for (const auto slot : node.inputs) inputs.push_back(read(slot, depth));
    if (scope.onCall && depth == 1 && &node == &function.nodes[function.result]) {
        scope.onCall(name, inputs);
    }

    if (native) return engine.native(*native, std::move(inputs), at);
    if (!provider) return engine.invoke(found->second, inputs, depth);

    Engine policy{scope, engine.reads, engine.remaining};
    auto value = policy.invoke(found->second, inputs, depth);
    engine.remaining = policy.remaining;
    return value;
}

} // namespace strix::expression
