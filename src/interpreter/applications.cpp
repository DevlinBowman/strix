// Resolve applications inside the existing expression frame. A successor
// keeps arguments and lexical bindings but must compute all live reads afresh.
#include "interpreter/functions/frame.hpp"

namespace strix::expression {

Value Frame::projected(const Evaluation& successor, Slot result, std::size_t depth) {
    const auto view = successor.withSymbols(engine.context.symbols);
    Engine next{view, engine.reads, engine.remaining};
    Frame child{next, function, {}, reading, pending};
    child.cache.resize(cache.size());
    for (const auto& parameter : function.parameters) {
        const auto slot = parameter.slot;
        if (!pending.count(slot)) child.cache[slot] = cache[slot];
    }

    const auto value = child.read(result, depth);
    engine.remaining = next.remaining;
    return value;
}

Value Frame::applicationNode(const Node& node, std::size_t depth) {
    const auto& view = engine.context.world;
    const auto& at = node.at;
    if (!view) at.fail("this evaluation has no action context", "Indeterminate", Phase::runtime);

    const auto& slots = node.inputs;
    const auto input = [&](Slot slot) -> std::optional<Scalar> {
        if (function.nodes[slot].kind == Kind::hole) return {};
        return single(slot, depth);
    };

    const auto first = slots.front();
    const auto& value = read(first, depth);
    const auto* scalar = std::get_if<Scalar>(&value);
    if (node.kind == Kind::inquiry) {
        if (node.text == "?" && scalar && std::holds_alternative<bool>(*scalar)) return value;
        const auto* event = scalar ? std::get_if<RecordedAction>(scalar) : nullptr;
        if (event) return event->data->answer(node.text, at);
        return view().inquire(specified(value, at), node.text, at);
    }
    if (node.kind == Kind::successor) {
        return view().after(specified(value, at), at, [&](const Evaluation& next) {
            return projected(next, slots.back(), depth);
        });
    }

    const auto* ref = scalar ? std::get_if<Reference>(scalar) : nullptr;
    if (!ref || ref->selected || ref->layer != Layer::world) {
        at.fail("expected a World operation at the head of " + node.text, "InvalidOperand", Phase::runtime);
    }

    Operation head{ref->name};
    const auto& operation = function.nodes[first];
    if (operation.kind == Kind::field) {
        const auto& owner = single(operation.inputs.front(), depth);
        const auto* actor = std::get_if<InstanceId>(&owner);
        if (!actor) at.fail("expected a live actor for " + operation.text, "InvalidOperand", Phase::runtime);
        head.actor = *actor;
        head.slot = operation.text;
    }

    Positions inputs;
    for (std::size_t i = 1; i < slots.size(); ++i) inputs.push_back(input(slots[i]));

    auto request = application(std::move(head), std::move(inputs));
    view().check(request, at);
    return request;
}

} // namespace strix::expression
