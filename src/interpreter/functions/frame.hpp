// Each invocation owns a fresh cache. Both branches remain visible in the
// graph, but only demanded bindings and the selected branch read live values.
#pragma once

#include "interpreter/functions/engine.hpp"
#include "standard/library.hpp"
#include "language/functions/operations.hpp"
#include "language/sequences/access.hpp"
#include "language/sequences/combine.hpp"

namespace strix::expression {

struct Frame {
    Engine& engine;
    const Function& function;
    std::vector<std::optional<Value>> cache;
    std::vector<bool> reading;
    std::map<Slot, std::pair<Parameter, Deferred>> pending;
    std::map<Slot, Location> locations = {};

    Value applicationNode(const Node& node, std::size_t depth);
    Value projected(const Evaluation& successor, Slot result, std::size_t depth);
    Value projection(const Node& node, std::size_t depth);
    Value relation(const Node& node, std::size_t depth);
    Value call(const Node& node, std::size_t depth);

    void supply(const Parameter& parameter, Value value) {
        const auto& input = function.nodes[parameter.slot];
        normalizeSequence(value, input.at);
        const auto label = function.name + "." + input.text;
        const auto* item = std::get_if<Scalar>(&value);
        const auto* id = item ? std::get_if<InstanceId>(item) : nullptr;
        if (parameter.live && !id) {
            input.at.fail(label + " requires a live instance", "InvalidOperand", Phase::runtime);
        }

        if (id) engine.instance(*id, input.at);
        const auto* ref = item ? std::get_if<Reference>(item) : nullptr;
        if (ref) engine.identify(*ref, input.at);

        engine.check(value, input.type, label, input.at);
        if (!parameter.membership.empty()) {
            if (!id) input.at.fail(label + " requires a live instance", "InvalidOperand", Phase::runtime);
            const auto& check = engine.context.memberOf;
            if (!check) input.at.fail("no membership evaluation for ^" + parameter.membership, "InvalidOperand", Phase::runtime);

            if (!check(parameter.membership, *id)) {
                throw UnmetMembership(input.at.location() + ": " + label + " requires ^" +
                                      parameter.membership + ", got ; " + id->name,
                                      {engine.context.symbols.layer, label, input.at});
            }
        }

        cache[parameter.slot] = std::move(value);
    }

    const Value& read(Slot slot, std::size_t depth) {
        if (cache[slot]) return *cache[slot];

        const auto& node = function.nodes[slot];
        const auto delayed = pending.find(slot);
        if (delayed != pending.end()) {
            const auto& [parameter, resolve] = delayed->second;
            auto source = resolve(engine.context);
            supply(parameter, source.contents(node.text));
            if (!source.field.empty()) {
                source.value.reset();
                locations.emplace(slot, std::move(source));
            }
            return *cache[slot];
        }

        if (reading[slot]) node.at.fail("cyclic binding " + function.name + "." + node.site, "InvalidOperand", Phase::runtime);
        if (depth >= 256) node.at.fail("expression depth exceeded in " + function.name, "EvaluationLimit", Phase::runtime);
        if (engine.remaining == 0) node.at.fail("evaluation limit exceeded in " + function.name, "EvaluationLimit", Phase::runtime);

        --engine.remaining;
        reading[slot] = true;
        Value result;
        try {
            result = compute(node, depth + 1);
            engine.check(result, node.type, function.name + "." + node.text, node.at);
        } catch (Failure& failure) {
            auto& finding = failure.diagnostic;
            if (finding.origin.path.empty()) {
                engine.context.symbols.explain(finding, function.name, node.site);
                if (finding.operation.empty()) finding.operation = node.text;
                for (const auto slot : node.inputs) {
                    const auto& input = function.nodes[slot];
                    if (input.kind != Kind::input && input.kind != Kind::field && input.kind != Kind::local) continue;
                    if (!cache[slot]) continue;

                    const auto* value = std::get_if<Scalar>(&*cache[slot]);
                    if (!value) continue;
                    const auto key = input.kind == Kind::field ? function.fieldPath(input) : input.text;
                    if (finding.type == "DivisionByZero" && !finding.facts.empty() && slot == node.inputs.back()) {
                        finding.facts.front().path = key;
                    } else {
                        finding.facts.push_back({key, *value});
                    }
                }
            }
            throw;
        }

        reading[slot] = false;

        cache[slot] = std::move(result);
        return *cache[slot];
    }

    const Scalar& single(Slot slot, std::size_t depth) {
        const auto* item = std::get_if<Scalar>(&read(slot, depth));
        if (!item) function.nodes[slot].at.fail("expected a scalar value", "InvalidOperand", Phase::runtime);
        return *item;
    }

    Value compute(const Node& node, std::size_t depth) {
        const auto& context = engine.context;
        const auto& args = node.inputs;
        const auto& at = node.at;
        const auto& text = node.text;
        switch (node.kind) {
        case Kind::projection:
            return projection(node, depth);
        case Kind::contract:
            return context.selected(text, at);
        case Kind::relation:
            return relation(node, depth);
        case Kind::application:
        case Kind::inquiry:
        case Kind::successor:
            return applicationNode(node, depth);
        case Kind::hole:
            at.fail("an open position needs a question", "Indeterminate", Phase::runtime);
        case Kind::literal:
            return scalar(context.catalog, node.type, text, at);
        case Kind::reference:
            if (const auto native = library::identity(text)) return *native;
            engine.identify(text, at);
            if (text.find('.') != std::string::npos) context.symbols.require(text);
            if (context.singleton) {
                if (const auto id = context.singleton(text)) return *id;
            }
            return Reference{text, false, context.symbols.layer};
        case Kind::instance:
            return InstanceId{text};
        case Kind::local:
            return read(args[0], depth);
        case Kind::parent:
            return context.parent(single(args[0], depth));
        case Kind::field: {
            const auto& owner = read(args[0], depth);
            if (const auto* rows = std::get_if<Ordered>(&owner)) return context.namedRow(*rows, text);

            return engine.field(node, single(args[0], depth), function.name == "_" && !node.addressed);
        }
        case Kind::index: {
            const auto& source = read(args[0], depth);
            const auto first = std::get<Number>(single(args[1], depth));
            std::optional<Number> last;
            if (args.size() == 3) last = std::get<Number>(single(args[2], depth));

            return sequence::select(source, first, last, at);
        }
        case Kind::unary:
            if (text == "#") {
                const auto& value = read(args[0], depth);
                if (context.world && std::holds_alternative<Scalar>(value)) {
                    return Scalar{context.world().count(value, at)};
                }
                return Scalar{sequence::length(value, at)};
            }
            return unary(text, single(args[0], depth), at);
        case Kind::ordered: {
            Ordered items;
            for (const auto input : args) items.push_back(sequence::pack(read(input, depth), at));
            sequence::validate(items, at);
            return items;
        }
        case Kind::binary: {
            if (text == "+") {
                const auto& left = read(args[0], depth);
                return sequence::combine(left, read(args[1], depth), at);
            }
            const auto& left = single(args[0], depth);
            if (text == "and" && !truth(left, at)) return false;
            if (text == "or" && truth(left, at)) return true;
            return binary(text, left, single(args[1], depth), at);
        }
        case Kind::choice: {
            const bool test = truth(single(args[0], depth), at);
            return read(args[test ? 1 : 2], depth);
        }
        case Kind::call:
            return call(node, depth);
        case Kind::missing:
            at.fail("missing -> in " + function.name, "Unbound", Phase::runtime);
        case Kind::input:
            at.fail("missing input " + text, "Unbound", Phase::runtime);
        }
        throw std::logic_error("unknown expression");
    }
};

} // namespace strix::expression
