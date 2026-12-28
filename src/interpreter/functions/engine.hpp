// Resolve ordinary references and live identities against the active evaluation.
// Type checks and field reads share this view, including during a preview.
#pragma once

#include "interpreter/evaluation.hpp"
#include "language/values.hpp"
#include "standard/library.hpp"

namespace strix::expression {

struct Engine {
    const Evaluation& context;
    std::vector<FieldRead>* reads = nullptr;
    std::size_t remaining = 100000;

    Value invoke(const Function& function, const std::vector<Value>& arguments, std::size_t depth,
                  const std::vector<Deferred>& deferred = {});

    Value native(const library::Operation& operation, std::vector<Value> values, const Source& at) const try {
        const auto& body = operation.signature;
        if (!operation.invoke) at.fail(body.name + " requires an output context", "IncompatibleType", Phase::runtime);
        if (values.size() != body.parameters.size()) at.fail(body.arityError(), "InvalidArity", Phase::runtime);

        for (std::size_t i = 0; i < values.size(); ++i) {
            const auto& node = body.nodes[body.parameters[i].slot];
            normalizeSequence(values[i], at);
            check(values[i], node.type, body.name + "." + node.text, at);
        }

        auto result = operation.invoke(values, at);
        check(result, body.output, body.name + " result", at);
        return result;
    } catch (Failure& failure) {
        const auto& body = operation.signature;
        auto& finding = failure.diagnostic;
        finding.phase = Phase::runtime;
        finding.operation = body.name;
        if (at.file == "<call>" || at.file == "<input>") {
            finding.origin = {Layer::strix, "Strix." + body.name.substr(2), body.at};
        }
        throw;
    }

    const Instance& instance(const InstanceId& id, const Source& at) const {
        if (!context.lookup) at.fail("no live world for ; " + id.name, "Unbound", Phase::runtime);
        return context.lookup(id);
    }

    void identify(const std::string& name, const Source& at) const {
        // An open argument may carry a known name before it can be dereferenced.
        if (!context.symbols.find(name)) at.fail("unknown definition @" + name, "Undefined", Phase::runtime);
    }

    void identify(const Reference& ref, const Source& at) const {
        if (ref.selected && primitive(ref.name)) return;
        if (ref.layer == Layer::strix && library::identity(ref.name)) return;
        if (ref.layer != Layer::universe || context.symbols.layer == Layer::universe) return identify(ref.name, at);
        if (!context.provider) at.fail("no Universe for @" + ref.name, "Undefined", Phase::runtime);

        const auto source = context.provider();
        if (!source.symbols.find(ref.name)) at.fail("unknown Universe definition @" + ref.name, "Undefined", Phase::runtime);
        source.symbols.require(ref.name);
    }

    void check(const Value& value, const std::string& type, const std::string& label, const Source& at) const {
        if (type.empty()) return;
        if (type.front() == '+') {
            const auto* items = std::get_if<Ordered>(&value);
            if (!items) at.fail(label + " expected " + library::annotation(type), "IncompatibleType", Phase::runtime);
            if (type == "+") return;

            const auto element = type.substr(1);
            for (const auto& item : *items) checkScalar(item, element, label, at);
            return;
        }

        const auto* item = std::get_if<Scalar>(&value);
        if (!item) at.fail(label + " expected ^" + type + ", got a collection", "IncompatibleType", Phase::runtime);
        checkScalar(*item, type, label, at);
    }

    void checkScalar(const Scalar& value, const std::string& type, const std::string& label, const Source& at) const {
        if (type.empty()) return;
        if (!primitive(type) && !context.catalog.knows(type)) context.symbols.require(type);

        const auto actual = context.typeOf(value, at);
        const auto* reference = std::get_if<Reference>(&value);
        if (reference && reference->layer == Layer::universe && context.provider) {
            at.fail(label + " expected " + library::annotation(type) + ", got a Universe reference @" + actual,
                    "IncompatibleType", Phase::runtime);
        }
        if (primitive(type)) {
            if (actual == type && !reference) return;
        } else if (context.catalog.is(actual, type)) {
            return;
        } else if (actual == type && reference) {
            if (reference->layer == Layer::strix && library::identity(type)) return;
            // A supplied role is addressable, even though the World cannot
            // instantiate the role itself as a data definition.
            const auto* symbol = context.symbols.find(type);
            if (symbol && symbol->supplied) return;
        }
        at.fail(label + " expected " + library::annotation(type) + ", got " + library::annotation(actual),
                "IncompatibleType", Phase::runtime);
    }

    Value field(const Node& node, const Scalar& subject, bool optional) const {
        const auto field = context.member(subject, node.text, {&node.at, reads});
        if (!field) {
            if (optional) throw UnmetMembership("no " + node.text + " on this candidate");
            if (const auto* ref = std::get_if<Reference>(&subject)) {
                node.at.fail("missing " + node.text + " on @" + ref->name, "Unbound", Phase::runtime);
            }
            if (const auto* id = std::get_if<InstanceId>(&subject)) {
                const auto& model = instance(*id, node.at).definition;
                const auto contract = context.catalog.read(model, node.text);
                if (contract.provided) throw UnmetMembership("no " + node.text + " for ; " + id->name);
                if (contract.derived) {
                    node.at.fail("no " + node.text + " for ; " + id->name, "Unbound", Phase::runtime);
                }
                node.at.fail("missing " + node.text + " on ; " + id->name, "Unbound", Phase::runtime);
            }
            node.at.fail("expected a definition or instance for ." + node.text, "IncompatibleType", Phase::runtime);
        }

        return *field;
    }
};

} // namespace strix::expression
